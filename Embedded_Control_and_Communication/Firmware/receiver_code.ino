// Receiver integration of Neil's PmsDemoProtection.h into existing firmware.
// ESP32 Arduino core 3.x. Single RUN controller; no additional header needed.
// WARNING: RUN may default ON before setup/reset; controlled bench sequencing
// and independent hardware protection are required. Do not attach a battery
// for validation. GPIO27 connects ONLY to existing transistor interface.
// Same 24-byte StatusPacket as Transmitter_Input_Protection.ino.
// General sensor/monitoring/residual faults use the existing communication/
// recovery indicator + STOP interlock, with precise cause in serial/BIT.
// IOUT and VOUT calibration and pre-D3 CV targets remain provisional.
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <atomic>
#include <Preferences.h>
#include <cmath>
#include <cstring>

#define ESPNOW_CHANNEL 1
uint8_t transmitterMAC[] = {0xE0, 0x8C, 0xFE, 0x6E, 0xFB, 0x30};

// Original receiver pinout
#define PIN_VIN_ADC 34
#define PIN_VOUT_ADC 36
#define PIN_IOUT_ADC 39
#define PIN_PGOOD 32
#define PIN_RUN 27
#define PIN_DAC 25

// Neil's measured zero-current baseline and nominal INA240 sensitivity.
// Calibrated millivolt readings; verify against meter in assembled setup.
#define VIN_SCALE (202.0f / 22.0f)
#define VOUT_SCALE 23.0f  // 220k / 10k divider; pre-D3 measurement
#define CURRENT_SCALE 0.500f
#define CURRENT_ZERO_OFFSET 0.149f
constexpr float VOUT_GAIN = 1.0f;   // adjust only from calibrated bench measurements
constexpr float VOUT_OFFSET = 0.0f;

// Updated input window: physical VIN 19–27 V, divided by 9.1818.
constexpr float VIN_MIN = 19.0f / VIN_SCALE;
constexpr float VIN_MAX = 27.0f / VIN_SCALE;
constexpr float VIN_RESTART = 2.18f; // preserve previous low-side hysteresis
constexpr float VIN_MAX_RESTART = 26.0f / VIN_SCALE; // proposed upper hysteresis

// BENCH ONLY: automatic cutoff disabled in standard version.
// Do not use enabled version with a battery; thresholds/timing are not pack-approved.
constexpr bool ENABLE_TAPER_CUTOFF = true;
constexpr float TERM_CURRENT_A = 0.10f;
constexpr float ARM_CURRENT_A = 0.20f;
constexpr float CV_TOLERANCE_V = 0.30f; // retain original startup residual-voltage limit
// Electronic-load demonstration only; allow measured ripple in 36 V taper qualification.
constexpr float CV_TAPER_TOLERANCE_36V = 0.60f;
constexpr unsigned long ARM_MS = 3000;
constexpr unsigned long CV_MS = 10000;
constexpr unsigned long TAPER_MS = 30000;
constexpr unsigned long MAX_SAMPLE_GAP_MS = 250;
constexpr unsigned long SENSOR_INTERVAL = 25;
constexpr unsigned long STATUS_INTERVAL = 200;
constexpr unsigned long DAC_SETTLE_TIME = 50;
// Provisional prior converter measurements. Confirm settled pre-D3 values
// and VOUT ADC calibration with Neil before the enabled bench test.
constexpr float CV_36V = 41.4157f;
constexpr float CV_48V = 53.436f;
constexpr float CV_52V = 57.668f;
constexpr float CV_60V = 66.335f;

// NEW: receiver-side communication timeout (nominal heartbeat: 1 s)
const unsigned long COMM_TIMEOUT = 3000;
unsigned long lastValidPacketMillis = 0;
bool haveValidPacket = false;
bool communicationFault = false;
bool stopRequired = false;

#define DAC_36V 255
#define DAC_48V 137
#define DAC_52V 93
#define DAC_60V 8
#define DAC_SAFE 255

// Command packet is unchanged; status packet includes safety flags.
struct CommandPacket {
  int mode;
  int command;
};
struct StatusPacket {
  float vin;
  float vout;
  float iout;
  bool pgood;
  bool charging;
  int mode;
  uint32_t safetyFlags;
};
static_assert(sizeof(StatusPacket) == 24, "Unexpected status packet layout");

// Safety-status flags shared by both ESP32s (status packet only).
constexpr uint32_t SAFETY_UV = 1u << 0;
constexpr uint32_t SAFETY_COMM = 1u << 1;
constexpr uint32_t SAFETY_STOP_REQUIRED = 1u << 2;
constexpr uint32_t SAFETY_LINK_FRESH = 1u << 3;
constexpr uint32_t SAFETY_START_PENDING = 1u << 4;
constexpr uint32_t SAFETY_OV = 1u << 5;
constexpr uint32_t SAFETY_TAPER_STOP = 1u << 6;
constexpr uint32_t SAFETY_TAPER_ENABLED = 1u << 7;
constexpr uint32_t SAFETY_WINDOW_V2 = 1u << 8; // capability marker



// Internal queue item only: timestamp received packet for freshness.
struct QueuedCommand {
  CommandPacket packet;
  unsigned long receivedAt;
};

// Explicit prototype avoids Arduino auto-prototype issues with custom types.
void processCommand(const QueuedCommand &item);
void sampleSensors();
void checkChargeTaper();
float converterCvTarget();

StatusPacket statusData;
int selectedMode = 0;
bool chargingRequested = false;
bool pendingStart = false;
bool startHeld = false;
bool undervoltageFault = false;
bool overvoltageFault = false;
bool taperStopped = false;
bool currentProven = false;
bool armTiming = false;
bool cvTiming = false;
bool taperTiming = false;
unsigned long armSince = 0;
unsigned long cvSince = 0;
unsigned long taperSince = 0;
bool protectionFault = false; // distinct locally; aggregate recovery flag on existing wire protocol
bool haveSensorSample = false;
unsigned long lastSensorSample = 0;
float adcVin = 0.0f, adcVout = 0.0f, adcIout = 0.0f;
float measuredVout = 0.0f, signedIout = 0.0f;
bool vinValid = false, signalsValid = false, measuredPgood = false;
bool espNowReady = false;
unsigned long startRequestMillis = 0;
unsigned long previousStatusMillis = 0;
unsigned long previousPrintMillis = 0;
QueueHandle_t commandQueue = NULL;
std::atomic<bool> queueOverflow(false);

// ======================================================
// BIT FAULT LOG: persistent, bounded local history
// ======================================================
// Storage is separate from the ESP-NOW packet structures.
// All flash writes occur in the main task AFTER disabling RUN.
// The newest 16 events are retained across ordinary power cycles.
constexpr uint32_t BIT_MAGIC = 0x42495431; // BIT1, format version 1
constexpr uint32_t BIT_CAPACITY = 16;
constexpr uint32_t BIT_UV = 1;
constexpr uint32_t BIT_COMM = 2;
constexpr uint32_t BIT_QUEUE = 3;
constexpr uint32_t BIT_OV = 4; // unchanged persisted record format
constexpr uint32_t BIT_SENSOR = 5;
constexpr uint32_t BIT_MONITOR = 6;
constexpr uint32_t BIT_RESIDUAL = 7;

struct BitEvent {
  uint32_t sequence;
  uint32_t session;
  uint32_t uptimeMs;
  uint32_t fault;
  int32_t mode;
  float vinAdc;
};
struct BitHistory {
  uint32_t magic;
  uint32_t count;
  uint32_t next;
  uint32_t sequence;
  BitEvent events[BIT_CAPACITY];
};
Preferences bitPreferences;
BitHistory bitHistory = {};
bool bitStorageReady = false;
uint32_t bitSession = 1;

const char* bitFaultName(uint32_t fault) {
  switch (fault) {
    case BIT_UV: return "UNDERVOLTAGE";
    case BIT_COMM: return "COMMUNICATION LOSS";
    case BIT_QUEUE: return "COMMAND QUEUE OVERFLOW";
    case BIT_OV: return "INPUT OVERVOLTAGE";
    case BIT_SENSOR: return "ADC SENSOR INVALID";
    case BIT_MONITOR: return "MONITORING DELAY";
    case BIT_RESIDUAL: return "RESIDUAL OUTPUT VOLTAGE";
    default: return "UNKNOWN";
  }
}

void initBitLog() {
  bitHistory.magic = BIT_MAGIC;
  if (!bitPreferences.begin("bitlog", false)) {
    Serial.println("BIT LOG ERROR: flash unavailable; RAM history only");
    return;
  }
  if (bitPreferences.isKey("history")) {
    BitHistory saved = {};
    if (bitPreferences.getBytesLength("history") != sizeof(saved) ||
        bitPreferences.getBytes("history", &saved, sizeof(saved)) != sizeof(saved) ||
        saved.magic != BIT_MAGIC || saved.count > BIT_CAPACITY ||
        saved.next >= BIT_CAPACITY) {
      Serial.println("BIT LOG ERROR: stored history invalid; RAM history only");
      bitPreferences.end();
      return;
    }
    bitHistory = saved;
    if (bitHistory.count > 0) {
      uint32_t last = (bitHistory.next + BIT_CAPACITY - 1) % BIT_CAPACITY;
      bitSession = bitHistory.events[last].session + 1;
    }
  }
  bitStorageReady = true;
  Serial.printf("BIT LOG READY: %lu saved events; send L to review while OFF\n",
                (unsigned long)bitHistory.count);
}

void recordBitFault(uint32_t fault, float vinAdc) {
  // Defensive guard: no flash writes while enabled or starting.
  if (chargingRequested || pendingStart || digitalRead(PIN_RUN) != HIGH) return;
  BitEvent &event = bitHistory.events[bitHistory.next];
  event.sequence = ++bitHistory.sequence;
  event.session = bitSession;
  event.uptimeMs = millis();
  event.fault = fault;
  event.mode = selectedMode;
  event.vinAdc = vinAdc;
  bitHistory.next = (bitHistory.next + 1) % BIT_CAPACITY;
  if (bitHistory.count < BIT_CAPACITY) ++bitHistory.count;

  bool saved = false;
  if (bitStorageReady) {
    saved = bitPreferences.putBytes("history", &bitHistory, sizeof(bitHistory)) == sizeof(bitHistory);
  }
  Serial.printf("BIT LOG #%lu: %s | Mode: %d | VIN ADC: %.3f V | %s\n",
                (unsigned long)event.sequence, bitFaultName(event.fault),
                (int)event.mode, event.vinAdc,
                saved ? "SAVED TO FLASH" : "NOT SAVED TO FLASH (RAM ONLY)");
}

void printBitLog() {
  Serial.println("===== BIT FAULT HISTORY =====");
  Serial.printf("Stored in memory: %lu / %lu events\n",
                (unsigned long)bitHistory.count, (unsigned long)BIT_CAPACITY);
  Serial.println("Times are receiver uptime, not wall-clock timestamps.");
  uint32_t oldest = (bitHistory.next + BIT_CAPACITY - bitHistory.count) % BIT_CAPACITY;
  for (uint32_t i = 0; i < bitHistory.count; ++i) {
    const BitEvent &event = bitHistory.events[(oldest + i) % BIT_CAPACITY];
    Serial.printf("#%lu | Session %lu | %lu ms | %s | Mode %d | VIN ADC %.3f V | VIN %.2f V\n",
                  (unsigned long)event.sequence, (unsigned long)event.session,
                  (unsigned long)event.uptimeMs, bitFaultName(event.fault),
                  (int)event.mode, event.vinAdc, event.vinAdc * VIN_SCALE);
  }
  Serial.println("===== END BIT FAULT HISTORY =====");
}

void serviceBitConsole() {
  // One byte per loop; no blocking serial reads.
  if (!Serial.available()) return;
  int c = Serial.read();
  if (c != 'L' && c != 'l') return;
  // Do not print an entire history during active control.
  if (chargingRequested || pendingStart || digitalRead(PIN_RUN) != HIGH) {
    Serial.println("BIT LOG: press STOP before reviewing history");
    return;
  }
  printBitLog();
}

struct AdcReading {
  float volts;
  bool clipped;
};

// Neil's calibrated sampling path, including an initial channel-settle read.
AdcReading readCalibrated(uint8_t pin);
AdcReading readCalibrated(uint8_t pin) {
  analogReadMilliVolts(pin);
  uint32_t sum = 0;
  bool clipped = false;
  for (int n = 0; n < 16; ++n) {
    if (analogRead(pin) >= 4080) clipped = true;
    sum += analogReadMilliVolts(pin);
    delayMicroseconds(100);
  }
  return {sum / 16000.0f, clipped};
}

void resetTaperTracking() {
  currentProven = false;
  armTiming = false;
  cvTiming = false;
  taperTiming = false;
}

// GPIO27 HIGH -> NPN ON -> LTC3779 RUN LOW -> converter disabled.
void disableCharger() {
  digitalWrite(PIN_RUN, HIGH);
  chargingRequested = false;
  pendingStart = false;
  resetTaperTracking();
}

void tripUndervoltage(float adcVin) {
  disableCharger();
  undervoltageFault = true;
  Serial.println("===== UNDERVOLTAGE FAULT =====");
  Serial.printf("VIN ADC: %.3f V | Scaled VIN: %.3f V\n", adcVin, adcVin * VIN_SCALE);
  Serial.println("RUN_CTRL HIGH; converter disabled");
  Serial.println("Restart requires VIN_ADC >= 2.18 V, VIN <= 26 V and new START");
  recordBitFault(BIT_UV, adcVin);
}

void tripOvervoltage(float adcVin) {
  disableCharger();
  overvoltageFault = true;
  Serial.println("===== INPUT OVERVOLTAGE FAULT =====");
  Serial.printf("VIN ADC: %.3f V | Scaled VIN: %.2f V\n", adcVin, adcVin * VIN_SCALE);
  Serial.println("RUN_CTRL HIGH; restore VIN to restart window and issue new START");
  recordBitFault(BIT_OV, adcVin);
}

void tripProtection(uint32_t kind, const char* reason) {
  disableCharger();
  protectionFault = true;
  stopRequired = true;
  startHeld = true;
  if (commandQueue != NULL) xQueueReset(commandQueue);
  Serial.printf("PROTECTION FAULT: %s; RUN_CTRL HIGH; STOP then START required\n", reason);
  recordBitFault(kind, adcVin);
}

void checkInputWindow(float voltage) {
  if (!chargingRequested && !pendingStart) return;
  if (voltage > VIN_MAX) tripOvervoltage(voltage);
  else if (!vinValid) tripProtection(BIT_SENSOR, "VIN ADC invalid/clipped");
  else if (voltage < VIN_MIN) tripUndervoltage(voltage);
}

// Reject START in either hysteresis band. This does not auto-enable RUN.
bool inputAllowsStart(float adcVin) {
  if (adcVin > VIN_MAX) { tripOvervoltage(adcVin); return false; }
  if (!vinValid) { tripProtection(BIT_SENSOR, "VIN ADC invalid/clipped"); return false; }
  if (adcVin < VIN_MIN) { tripUndervoltage(adcVin); return false; }
  if (adcVin < VIN_RESTART || adcVin > VIN_MAX_RESTART) {
    disableCharger();
    Serial.println("START BLOCKED: VIN in restart hysteresis band");
    return false;
  }
  return true;
}

bool linkFresh() {
  return haveValidPacket && (millis() - lastValidPacketMillis < COMM_TIMEOUT);
}

// NEW: keep shutdown latched even after valid packets return.
void tripCommunication() {
  disableCharger();
  communicationFault = true;
  stopRequired = true;
  startHeld = true;
  haveValidPacket = false;
  xQueueReset(commandQueue);
  Serial.println("===== COMMUNICATION LOSS FAULT =====");
  Serial.println("No valid transmitter packet for 3000 ms");
  Serial.println("RUN_CTRL HIGH; converter disabled");
  Serial.println("Reconnect, press STOP, then press START");
  recordBitFault(BIT_COMM, adcVin);
}

void checkCommunication() {
  if (haveValidPacket && !linkFresh()) {
    tripCommunication();
  }
}

void requestStart() {
  if (!linkFresh() || stopRequired) {
    disableCharger();
    Serial.println("START REJECTED: restore link and press STOP first");
    return;
  }
  if (selectedMode == 0) {
    disableCharger();
    Serial.println("START REJECTED: select voltage first");
    return;
  }
  sampleSensors();
  if (!linkFresh() || stopRequired) return;
  if (!inputAllowsStart(adcVin)) {
    Serial.println("START REJECTED: VIN outside restart window");
    return;
  }
  disableCharger();
  pendingStart = true;
  startRequestMillis = millis();
  Serial.println("START accepted, waiting for DAC");
}

void servicePendingStart() {
  if (!pendingStart || millis() - startRequestMillis < DAC_SETTLE_TIME) return;
  if (!linkFresh() || stopRequired) {
    disableCharger();
    return;
  }
  sampleSensors();
  if (!pendingStart) return; // sampling may already have tripped a fault
  if (!inputAllowsStart(adcVin)) return;
  const float target = converterCvTarget();
  if (target <= 0.0f || measuredVout > target + CV_TOLERANCE_V) {
    tripProtection(BIT_RESIDUAL, "Residual output above selected CV band");
    return;
  }
  // Recheck the link after ADC sampling, before asserting RUN.
  if (!linkFresh() || stopRequired || queueOverflow.load()) {
    disableCharger();
    return;
  }
  undervoltageFault = false;
  overvoltageFault = false;
  taperStopped = false;
  resetTaperTracking();
  communicationFault = false;
  protectionFault = false;
  digitalWrite(PIN_RUN, LOW);
  chargingRequested = true;
  pendingStart = false;
  Serial.println("RUN_CTRL LOW; converter enabled");
}

bool validMode(int mode) {
  return mode == 0 || mode == 36 || mode == 48 || mode == 52 || mode == 60;
}

bool setVoltageMode(int mode) {
  int dacCode;
  switch (mode) {
    case 36: dacCode = DAC_36V; break;
    case 48: dacCode = DAC_48V; break;
    case 52: dacCode = DAC_52V; break;
    case 60: dacCode = DAC_60V; break;
    case 0:
      disableCharger();
      dacWrite(PIN_DAC, DAC_SAFE);
      selectedMode = 0;
      taperStopped = false;
      Serial.println("Mode: OFF");
      return true;
    default: return false;
  }
  dacWrite(PIN_DAC, dacCode);
  taperStopped = false;
  resetTaperTracking();
  selectedMode = mode;
  Serial.printf("Voltage mode: %d V | DAC code: %d\n", mode, dacCode);
  return true;
}

// Arduino-ESP32 3.x receive callback. No ADC, delays or control in Wi-Fi task.
void onDataRecv(const esp_now_recv_info_t *info, const uint8_t *data, int len) {
  if (info == NULL || data == NULL || memcmp(info->src_addr, transmitterMAC, 6) != 0) return;
  if (len != sizeof(CommandPacket)) return;
  QueuedCommand item;
  memcpy(&item.packet, data, sizeof(CommandPacket));
  item.receivedAt = millis();
  if (xQueueSend(commandQueue, &item, 0) != pdPASS) queueOverflow.store(true);
}

void processCommand(const QueuedCommand &item) {
  const CommandPacket &packet = item.packet;
  // Discard old queued packets; do not refresh the watchdog with invalid data.
  if (millis() - item.receivedAt >= COMM_TIMEOUT) return;
  if (packet.command < 0 || packet.command > 2 || !validMode(packet.mode)) {
    disableCharger();
    startHeld = true;
    if (!validMode(packet.mode)) {
      dacWrite(PIN_DAC, DAC_SAFE);
      selectedMode = 0;
    }
    Serial.println("ERROR: Invalid command or mode; converter disabled");
    return;
  }

  bool wasFresh = linkFresh();
  lastValidPacketMillis = item.receivedAt;
  haveValidPacket = true;
  if (!wasFresh) Serial.println("Valid transmitter link received");

  bool newStart = (packet.command == 1 && !startHeld);
  startHeld = (packet.command == 1);

  // STOP acknowledges a communication fault, but does not start the converter.
  // communicationFault stays visible until a successful fresh START.
  if (packet.command == 2) {
    bool wasActive = chargingRequested || pendingStart || stopRequired;
    disableCharger();
    stopRequired = false;
    if (wasActive) Serial.println("STOP: Converter disabled; restart interlock acknowledged");
  }

  if (packet.mode == 0) {
    if (selectedMode != 0) setVoltageMode(0);
    else disableCharger();
    return;
  }

  bool activeModeChange = (packet.mode != selectedMode) && (chargingRequested || pendingStart);
  if (activeModeChange) {
    disableCharger();
    Serial.println("Mode change: Converter disabled; new START required");
  }
  if (packet.mode != selectedMode) setVoltageMode(packet.mode);
  if (activeModeChange) return;
  if (newStart && !chargingRequested && !pendingStart) requestStart();
}

float converterCvTarget() {
  switch (selectedMode) {
    case 36: return CV_36V;
    case 48: return CV_48V;
    case 52: return CV_52V;
    case 60: return CV_60V;
    default: return 0.0f;
  }
}

void checkMonitoringGap() {
  if (chargingRequested && (!haveSensorSample || millis() - lastSensorSample > MAX_SAMPLE_GAP_MS)) {
    tripProtection(BIT_MONITOR, "Sensor monitoring delayed >250 ms");
  }
}

// Sample at ~25 ms independent of the 200 ms telemetry interval.
// Check VIN before spending time on the other channels.
void sampleSensors() {
  checkMonitoringGap();
  const AdcReading in = readCalibrated(PIN_VIN_ADC);
  adcVin = in.volts;
  vinValid = !in.clipped && adcVin < 3.05f && std::isfinite(adcVin);
  checkInputWindow(adcVin);
  const AdcReading out = readCalibrated(PIN_VOUT_ADC);
  const AdcReading amp = readCalibrated(PIN_IOUT_ADC);
  adcVout = out.volts;
  adcIout = amp.volts;
  measuredVout = adcVout * VOUT_SCALE * VOUT_GAIN + VOUT_OFFSET;
  signedIout = (adcIout - CURRENT_ZERO_OFFSET) / CURRENT_SCALE;
  measuredPgood = digitalRead(PIN_PGOOD);
  signalsValid = !out.clipped && !amp.clipped && adcVout < 3.05f &&
      adcIout >= 0.10f && adcIout < 1.24f &&
      std::isfinite(measuredVout) && std::isfinite(signedIout) && signedIout >= -0.01f;
  checkMonitoringGap(); // catch a long sampling delay before accepting the new sample
  lastSensorSample = millis();
  haveSensorSample = true;
  if ((chargingRequested || pendingStart) && !signalsValid) {
    tripProtection(BIT_SENSOR, "Output/current ADC invalid or clipped");
  }
  checkCommunication();
  checkChargeTaper();
}

bool heldFor(bool condition, bool &running, unsigned long &since,
             unsigned long now, unsigned long duration) {
  if (!condition) { running = false; return false; }
  if (!running) { running = true; since = now; }
  return now - since >= duration;
}

// Neil's three independent dwell stages. PGOOD and fresh communications
// are additional guards from our existing receiver implementation.
void checkChargeTaper() {
  if (!ENABLE_TAPER_CUTOFF || !chargingRequested || pendingStart ||
      !signalsValid || !linkFresh() || undervoltageFault || overvoltageFault ||
      communicationFault || protectionFault) {
    resetTaperTracking();
    return;
  }
  const unsigned long now = lastSensorSample;
  if (!currentProven && heldFor(signedIout >= ARM_CURRENT_A, armTiming, armSince, now, ARM_MS)) {
    currentProven = true;
  }
  const float target = converterCvTarget();
  const float taperTolerance = selectedMode == 36 ? CV_TAPER_TOLERANCE_36V : CV_TOLERANCE_V;
  const bool nearCv = measuredPgood && target > 0.0f && std::fabs(measuredVout - target) <= taperTolerance;
  const bool cvQualified = heldFor(currentProven && nearCv, cvTiming, cvSince, now, CV_MS);
  const bool lowCurrent = signedIout >= -0.01f && signedIout < TERM_CURRENT_A;
  if (heldFor(cvQualified && lowCurrent, taperTiming, taperSince, now, TAPER_MS)) {
    disableCharger();
    taperStopped = true;
    Serial.println("LOW-CURRENT CUTOFF: RUN_CTRL HIGH; qualified taper, not verified full battery");
  }
}

void sendStatus() {
  // Use latest sampled values. The existing wire format cannot represent
  // individual sensor validity; the recovery flag identifies a protection trip.
  statusData.vin = adcVin * VIN_SCALE;
  statusData.vout = measuredVout;
  statusData.iout = signedIout < 0.0f ? 0.0f : signedIout;
  statusData.pgood = measuredPgood;

  statusData.charging = chargingRequested;
  statusData.mode = selectedMode;
  // Report actual receiver state, not inferred transmitter state.
  statusData.safetyFlags = SAFETY_WINDOW_V2;
  if (overvoltageFault) statusData.safetyFlags |= SAFETY_OV;
  if (taperStopped) statusData.safetyFlags |= SAFETY_TAPER_STOP;
  if (ENABLE_TAPER_CUTOFF) statusData.safetyFlags |= SAFETY_TAPER_ENABLED;
  if (undervoltageFault) statusData.safetyFlags |= SAFETY_UV;
  if (communicationFault || protectionFault) statusData.safetyFlags |= SAFETY_COMM;
  if (stopRequired) statusData.safetyFlags |= SAFETY_STOP_REQUIRED;
  if (linkFresh()) statusData.safetyFlags |= SAFETY_LINK_FRESH;
  if (pendingStart) statusData.safetyFlags |= SAFETY_START_PENDING;
  esp_err_t result = esp_now_send(transmitterMAC, (uint8_t *)&statusData, sizeof(statusData));

  if (millis() - previousPrintMillis >= 1000) {
    previousPrintMillis = millis();
    Serial.println("===== RECEIVER STATUS =====");
    Serial.printf("VIN ADC: %.3f V | VIN: %.2f V\n", adcVin, statusData.vin);
    Serial.printf("VOUT: %.2f V | IOUT: %.3f A | IOUT ADC: %.3f V\n", statusData.vout, statusData.iout, adcIout);
    Serial.printf("PGOOD: %s | Charging: %s | Mode: %d\n", statusData.pgood ? "GOOD" : "NOT GOOD", chargingRequested ? "ON" : "OFF", selectedMode);
    Serial.printf("RUN_CTRL: %s\n", digitalRead(PIN_RUN) ? "HIGH" : "LOW");
    Serial.printf("Undervoltage Fault: %s\n", undervoltageFault ? "ACTIVE" : "NONE");
    Serial.printf("Input Overvoltage Fault: %s\n", overvoltageFault ? "ACTIVE" : "NONE");
    Serial.printf("Low-current cutoff: %s\n", taperStopped ? "STOPPED (verify battery)" : ENABLE_TAPER_CUTOFF ? "MONITORING" : "DISABLED - calibration pending");
    Serial.printf("Transmitter Link: %s\n", linkFresh() ? "CONNECTED" : "NO VALID PACKETS");
    Serial.printf("Communication Fault: %s\n", communicationFault ? "ACTIVE" : "NONE");
    Serial.printf("Sensor/monitoring/recovery Fault: %s | ADC valid: VIN %s, VOUT/IOUT %s\n",
                  protectionFault ? "ACTIVE" : "NONE", vinValid ? "YES" : "NO", signalsValid ? "YES" : "NO");
    if (ENABLE_TAPER_CUTOFF && chargingRequested) {
      Serial.printf("Taper stage: %s\n", !currentProven ? "WAITING FOR CURRENT" :
          !cvTiming || lastSensorSample - cvSince < CV_MS ? "WAITING FOR CV" :
          taperTiming ? "LOW CURRENT TIMER" : "CV QUALIFIED");
    }
    Serial.printf("STOP required before START: %s\n", stopRequired ? "YES" : "NO");
    Serial.printf("ESP-NOW send: %s\n", result == ESP_OK ? "QUEUED" : "ERROR");
  }
}

void setup() {
  digitalWrite(PIN_RUN, HIGH);
  pinMode(PIN_RUN, OUTPUT);
  disableCharger();
  dacWrite(PIN_DAC, DAC_SAFE);
  Serial.begin(115200);
  analogReadResolution(12);
  analogSetPinAttenuation(PIN_VIN_ADC, ADC_11db);
  analogSetPinAttenuation(PIN_VOUT_ADC, ADC_11db);
  analogSetPinAttenuation(PIN_IOUT_ADC, ADC_2_5db);
  pinMode(PIN_VIN_ADC, INPUT);
  pinMode(PIN_VOUT_ADC, INPUT);
  pinMode(PIN_IOUT_ADC, INPUT);
  pinMode(PIN_PGOOD, INPUT_PULLUP);
  initBitLog();

  commandQueue = xQueueCreate(16, sizeof(QueuedCommand));
  if (commandQueue == NULL) { Serial.println("ERROR: Command queue failed"); return; }
  WiFi.mode(WIFI_STA);
  if (esp_wifi_set_channel(ESPNOW_CHANNEL, WIFI_SECOND_CHAN_NONE) != ESP_OK) {
    Serial.println("ERROR: Wi-Fi channel setup failed"); return;
  }
  Serial.print("Receiver MAC: "); Serial.println(WiFi.macAddress());
  if (esp_now_init() != ESP_OK) { Serial.println("ERROR: ESP-NOW init failed"); return; }
  esp_now_peer_info_t peerInfo = {};
  memcpy(peerInfo.peer_addr, transmitterMAC, 6);
  peerInfo.channel = ESPNOW_CHANNEL;
  peerInfo.encrypt = false;
  if (esp_now_add_peer(&peerInfo) != ESP_OK) { Serial.println("ERROR: Peer setup failed"); return; }
  if (esp_now_register_recv_cb(onDataRecv) != ESP_OK) { Serial.println("ERROR: Receive callback failed"); return; }
  espNowReady = true;
  Serial.println("===== RECEIVER READY =====");
  Serial.println("Converter starts DISABLED");
  Serial.println("VIN shutdown below 19 V or above 27 V; restart window ~20.02–26 V");
  Serial.println("Communication timeout: 3000 ms");
  Serial.println("ADC: calibrated mV; IOUT baseline 0.149 V, 0.500 V/A");
  Serial.println(ENABLE_TAPER_CUTOFF ? "ELECTRONIC-LOAD BENCH ONLY: taper cutoff enabled" : "Taper cutoff disabled pending calibration/bench validation");
}

void loop() {
  if (!espNowReady) { disableCharger(); serviceBitConsole(); delay(10); return; }
  checkMonitoringGap();
  checkCommunication();
  if (!haveSensorSample || millis() - lastSensorSample >= SENSOR_INTERVAL) sampleSensors();
  if (queueOverflow.exchange(false)) {
    disableCharger();
    xQueueReset(commandQueue);
    startHeld = true;
    stopRequired = true;
    communicationFault = true;
    Serial.println("FAULT: Command queue overflow; STOP then START required");
    recordBitFault(BIT_QUEUE, adcVin);
  }
  QueuedCommand item;
  for (int i = 0; i < 16; i++) {
    checkMonitoringGap();
    checkCommunication();
    if (!haveSensorSample || millis() - lastSensorSample >= SENSOR_INTERVAL) sampleSensors();
    if (xQueueReceive(commandQueue, &item, 0) != pdPASS) break;
    processCommand(item);
  }
  checkCommunication();
  servicePendingStart();
  if (millis() - previousStatusMillis >= STATUS_INTERVAL) {
    previousStatusMillis = millis();
    sendStatus();
  }
  serviceBitConsole();
}
