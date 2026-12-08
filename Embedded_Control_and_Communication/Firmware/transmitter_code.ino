#include <WiFi.h>
#include <WebServer.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <freertos/FreeRTOS.h>
#include <stddef.h>

// ======================================================
// SETTINGS
// ======================================================

#define ESPNOW_CHANNEL 1

const char* ssid = "ScooterCharger";
const char* password = "charger123";

WebServer server(80);


// ======================================================
// AMMAR UART
// ======================================================

#define AMMAR_RX 3
#define AMMAR_TX 1

HardwareSerial AmmarSerial(1);

unsigned long lastAmmarPacket = 0;

float ammarVoltage = 0.0;
float ammarQFactor = 0.0;

String ammarRawLog = "Waiting for Ammar...";

char ammarBuffer[100];
int ammarBufferIndex = 0;


// ======================================================
// LOCAL WPT STATUS PINS
// ======================================================

const int WPT_OK_PIN = 35;
const int WPT_FAULT_PIN = 34;

bool hardwareFault = false;


// ======================================================
// RECEIVER MAC
// ======================================================

uint8_t receiverMAC[] = {
  0xE0, 0x8C, 0xFE, 0x78, 0x9F, 0xD8
};


// ======================================================
// ESP-NOW PACKETS
// ======================================================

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
static_assert(offsetof(StatusPacket, safetyFlags) == 20, "Unexpected legacy packet layout");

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




CommandPacket commandData;
StatusPacket receiverStatus;
portMUX_TYPE receiverStatusMux = portMUX_INITIALIZER_UNLOCKED;
bool receiverSafetyAvailable = false;


// ======================================================
// SYSTEM VARIABLES
// ======================================================

int selectedMode = 0;

bool chargingRequested = false;

bool receiverHasResponded = false;

unsigned long lastReceiverPacket = 0;

bool lastEspNowSendOK = false;

// ESP-NOW heartbeat
unsigned long lastHeartbeat = 0;
const unsigned long HEARTBEAT_INTERVAL = 1000;


// ======================================================
// CONNECTION STATUS
// ======================================================

// Use a coherent snapshot of telemetry received in the Wi-Fi task.
void getReceiverSnapshot(StatusPacket &snapshot, bool &connected, bool &safetyAvailable)
{
  unsigned long lastPacket;
  bool hasResponded;
  portENTER_CRITICAL(&receiverStatusMux);
  snapshot = receiverStatus;
  lastPacket = lastReceiverPacket;
  hasResponded = receiverHasResponded;
  safetyAvailable = receiverSafetyAvailable;
  portEXIT_CRITICAL(&receiverStatusMux);
  connected = hasResponded && (millis() - lastPacket <= 3000);
  safetyAvailable = connected && safetyAvailable;
}


bool ammarConnected()
{
  if (lastAmmarPacket == 0)
    return false;

  return
    (millis() - lastAmmarPacket)
    <= 7000;
}


// ======================================================
// MODE NAME
// ======================================================

String getModeName()
{
  if (selectedMode == 36)
    return "36V";

  if (selectedMode == 48)
    return "48V";

  if (selectedMode == 52)
    return "52V";

  if (selectedMode == 60)
    return "60V";

  return "OFF";
}


// ======================================================
// WPT STATE
// ======================================================

String getWptState()
{
  bool ok =
    digitalRead(WPT_OK_PIN);

  bool fault =
    digitalRead(WPT_FAULT_PIN);


  if (hardwareFault)
    return "FAULT";

  if (ok && !fault)
    return "NORMAL";

  if (!ok && !fault)
    return "OFF";

  return "FAULT";
}


// ======================================================
// PROCESS AMMAR MESSAGE
// ======================================================

void processAmmarMessage(
  const char* message
)
{
  const char* vPosition =
    strstr(
      message,
      "V: "
    );


  const char* qPosition =
    strstr(
      message,
      "Q: "
    );


  if (
    vPosition != NULL
    &&
    qPosition != NULL
  )
  {

    ammarVoltage =
      atof(
        vPosition + 3
      );


    ammarQFactor =
      atof(
        qPosition + 3
      );


    ammarRawLog =
      String(message);


    lastAmmarPacket =
      millis();
  }
}


// ======================================================
// NON-BLOCKING AMMAR UART
// ======================================================

void readAmmarUART()
{
  while (
    AmmarSerial.available() > 0
  )
  {

    char incomingChar =
      AmmarSerial.read();


    if (incomingChar == '\r')
      continue;


    if (incomingChar == '\n')
    {

      ammarBuffer[
        ammarBufferIndex
      ] = '\0';


      if (
        ammarBufferIndex > 0
      )
      {

        processAmmarMessage(
          ammarBuffer
        );
      }


      ammarBufferIndex = 0;
    }


    else
    {

      if (
        ammarBufferIndex
        <
        sizeof(ammarBuffer) - 1
      )
      {

        ammarBuffer[
          ammarBufferIndex
        ] = incomingChar;


        ammarBufferIndex++;
      }

      else
      {

        ammarBufferIndex = 0;
      }
    }
  }
}


// ======================================================
// RECEIVE RECEIVER STATUS
// ======================================================

void onDataRecv(
  const esp_now_recv_info_t *info,
  const uint8_t *data,
  int len
)
{
  if (info == NULL || data == NULL ||
      memcmp(info->src_addr, receiverMAC, 6) != 0) return;

  // The original 20-byte packet still works for telemetry during staged upload.
  // Only the new 24-byte packet provides actual fault information.
  const bool hasSafety = len == sizeof(StatusPacket);
  if (!hasSafety && len != offsetof(StatusPacket, safetyFlags)) return;
  StatusPacket incoming = {};
  memcpy(&incoming, data, len);
  portENTER_CRITICAL(&receiverStatusMux);
  receiverStatus = incoming;
  lastReceiverPacket = millis();
  receiverHasResponded = true;
  receiverSafetyAvailable = hasSafety;
  portEXIT_CRITICAL(&receiverStatusMux);
}


// ======================================================
// SEND ESP-NOW COMMAND
// ======================================================

void sendEspNowCommand(
  int command
)
{
  commandData.mode =
    selectedMode;


  commandData.command =
    command;


  esp_err_t result =
    esp_now_send(
      receiverMAC,
      (uint8_t *)&commandData,
      sizeof(commandData)
    );


  lastEspNowSendOK =
    (result == ESP_OK);
}


// ======================================================
// WEB PAGE
// ======================================================

void handleRoot()
{
  String html = R"rawliteral(

<!DOCTYPE html>

<html>

<head>

<meta name="viewport"
content="width=device-width, initial-scale=1">

<title>
Wireless Scooter Charger
</title>


<style>

body {
  margin: 0;
  font-family: Arial, sans-serif;
  background-color: #08111f;
  color: white;
}

.container {
  max-width: 750px;
  margin: auto;
  padding: 20px;
}

h1 {
  text-align: center;
  margin-bottom: 5px;
}

.subtitle {
  text-align: center;
  color: #9ca3af;
  margin-bottom: 25px;
}

.card {
  background-color: #111c2e;
  border-radius: 14px;
  padding: 18px;
  margin-bottom: 16px;
}

.card h2 {
  margin-top: 0;
  font-size: 19px;
}

.row {
  display: flex;
  justify-content: space-between;
  padding: 8px 0;
  border-bottom: 1px solid #243044;
}

.row:last-child {
  border-bottom: none;
}

.label {
  color: #aeb8c7;
}

.value {
  font-weight: bold;
}

.mode-buttons {
  display: grid;
  grid-template-columns: repeat(5, 1fr);
  gap: 8px;
}

.control-buttons {
  display: grid;
  grid-template-columns: 1fr 1fr 1fr;
  gap: 10px;
  margin-top: 15px;
}

button {
  border: none;
  border-radius: 8px;
  padding: 13px 5px;
  font-size: 15px;
  cursor: pointer;
  background-color: #243044;
  color: white;
}

button:hover {
  background-color: #34445e;
}

.start {
  background-color: #157347;
}

.stop {
  background-color: #b02a37;
}

.override {
  background-color: #f0ad4e;
  color: black;
  font-weight: bold;
}

.good {
  color: #52d273;
}

.bad {
  color: #ff6464;
}

.warning {
  color: #f0c65a;
}

#message {
  text-align: center;
  margin-top: 15px;
  color: #cbd5e1;
}

.terminal {
  background-color: black;
  color: #00ff00;
  font-family: 'Courier New', monospace;
  padding: 12px;
  border-radius: 8px;
  font-size: 14px;
  min-height: 130px;
  white-space: pre-line;
}

</style>

</head>


<body>

<div class="container">


<h1>
Wireless Scooter Charger
</h1>

<div class="subtitle">
Embedded Control & Communication
</div>


<div class="card">

<h2>
Communication Status
</h2>


<div class="row">
<span class="label">
Ammar UART
</span>

<span
class="value"
id="ammarLink">
---
</span>
</div>


<div class="row">
<span class="label">
Receiver ESP-NOW
</span>

<span
class="value"
id="receiverLink">
---
</span>
</div>


<div class="row">
<span class="label">
Last ESP-NOW Send
</span>

<span
class="value"
id="espSend">
---
</span>
</div>

</div>


<div class="card">
<h2>Receiver Safety Status</h2>
<div id="safetySummary" class="warning" role="status" aria-live="polite">Waiting for receiver safety data...</div>
<div class="row"><span class="label">Undervoltage fault</span><span class="value warning" id="uvFault">UNKNOWN</span></div>
<div class="row"><span class="label">Communication / recovery fault</span><span class="value warning" id="commFault">UNKNOWN</span></div>
<div class="row"><span class="label">Transmitter link (receiver view)</span><span class="value warning" id="rxLink">UNKNOWN</span></div>
<div class="row"><span class="label">STOP required before START</span><span class="value warning" id="stopRequired">UNKNOWN</span></div>
<div class="row"><span class="label">Input overvoltage fault</span><span class="value warning" id="ovFault">UNKNOWN</span></div>
<div class="row"><span class="label">Low-current cutoff</span><span class="value warning" id="taperStatus">UNKNOWN</span></div>
<div class="row"><span class="label">Output overvoltage / overcurrent</span><span class="value warning">NOT REPORTED</span></div>
<div class="row"><span class="label">Charging failure detection</span><span class="value warning">NOT REPORTED</span></div>
</div>

<div class="card">

<h2>
Voltage Selection
</h2>


<div class="mode-buttons">

<button onclick="setMode(0)">
OFF
</button>

<button onclick="setMode(36)">
36V
</button>

<button onclick="setMode(48)">
48V
</button>

<button onclick="setMode(52)">
52V
</button>

<button onclick="setMode(60)">
60V
</button>

</div>


<div class="control-buttons">

<button
class="start"
onclick="startCharging()">
START
</button>

<button
class="stop"
onclick="stopCharging()">
STOP
</button>

<button
class="override"
onclick="overrideCharging()">
OVERRIDE
</button>

</div>


<div id="message"></div>

</div>


<div class="card">

<h2>
Ammar / Transmitter Measurements
</h2>


<div class="row">
<span class="label">
Input Voltage
</span>

<span
class="value"
id="ammarVoltage">
-- V
</span>
</div>


<div class="row">
<span class="label">
Q-Factor
</span>

<span
class="value"
id="ammarQ">
--
</span>
</div>


<div class="row">
<span class="label">
WPT Status
</span>

<span
class="value"
id="wptState">
---
</span>
</div>

</div>


<div class="card">

<h2>
Neil / Receiver Measurements
</h2>


<div class="row">
<span class="label">VIN</span>
<span class="value" id="vin">-- V</span>
</div>


<div class="row">
<span class="label">VOUT</span>
<span class="value" id="vout">-- V</span>
</div>


<div class="row">
<span class="label">IOUT</span>
<span class="value" id="iout">-- A</span>
</div>


<div class="row">
<span class="label">Output Power</span>
<span class="value" id="power">-- W</span>
</div>


<div class="row">
<span class="label">PGOOD</span>
<span class="value" id="pgood">---</span>
</div>


<div class="row">
<span class="label">Charging</span>
<span class="value" id="charging">---</span>
</div>


<div class="row">
<span class="label">Mode</span>
<span class="value" id="mode">---</span>
</div>

</div>


<div class="card">

<h2>
Ammar Live Data
</h2>

<div
class="terminal"
id="ammarTerminal">

Waiting for Ammar...

</div>

</div>


</div>


<script>


function setMode(mode)
{
  fetch("/select?mode=" + mode)
  .then(r => r.text())
  .then(d => {

    document.getElementById(
      "message"
    ).innerText = d;

    updateStatus();
  });
}


function startCharging()
{
  fetch("/start")
  .then(r => r.text())
  .then(d => {

    document.getElementById(
      "message"
    ).innerText = d;

    updateStatus();
  });
}


function stopCharging()
{
  fetch("/stop")
  .then(r => r.text())
  .then(d => {

    document.getElementById(
      "message"
    ).innerText = d;

    updateStatus();
  });
}


function overrideCharging()
{
  fetch("/override")
  .then(r => r.text())
  .then(d => {

    document.getElementById(
      "message"
    ).innerText = d;
  });
}


function showSafety(id, value, style) {
  const el = document.getElementById(id);
  el.innerText = value;
  el.className = "value " + style;
}

function clearReceiverMeasurements() {
  ["vin", "vout", "iout", "power", "pgood", "charging", "mode"].forEach(id => {
    const el = document.getElementById(id);
    el.innerText = "--";
    el.className = "value warning";
  });
}

function renderSafety(data) {
  const summary = document.getElementById("safetySummary");
  if (!data || !data.receiver_connected || !data.safety_available) {
    ["uvFault", "commFault", "rxLink", "stopRequired", "ovFault", "taperStatus"].forEach(id => showSafety(id, "UNKNOWN", "warning"));
    summary.className = "warning";
    summary.innerText = !data ? "Web connection lost - receiver status unknown" :
      !data.receiver_connected ? "Receiver disconnected - fault status unknown" :
      "Receiver firmware does not report safety flags";
    if (!data || !data.receiver_connected) {
      clearReceiverMeasurements();
      showSafety("receiverLink", !data ? "UNKNOWN" : "DISCONNECTED", "bad");
    }
    return;
  }
  showSafety("uvFault", data.uv_fault ? "ACTIVE" : "NONE", data.uv_fault ? "bad" : "good");
  showSafety("commFault", data.comm_fault ? "ACTIVE" : "NONE", data.comm_fault ? "bad" : "good");
  showSafety("rxLink", data.rx_link_fresh ? "CONNECTED" : "LOST", data.rx_link_fresh ? "good" : "bad");
  showSafety("stopRequired", data.stop_required ? "YES" : "NO", data.stop_required ? "bad" : "good");
  showSafety("ovFault", !data.window_v2 ? "NOT REPORTED" : data.ov_fault ? "ACTIVE" : "NONE",
    !data.window_v2 ? "warning" : data.ov_fault ? "bad" : "good");
  showSafety("taperStatus", !data.window_v2 ? "NOT REPORTED" : data.taper_stopped ? "STOPPED - VERIFY BATTERY" : data.taper_enabled ? "MONITORING" : "DISABLED - CALIBRATION PENDING", "warning");
  if (data.stop_required || !data.rx_link_fresh) {
    summary.className = "bad";
    summary.innerText = "Link/recovery fault - restore link and press STOP, then START when VIN is valid.";
  } else if (data.ov_fault && data.window_v2) {
    summary.className = "bad";
    summary.innerText = "Input overvoltage - restore VIN to 26 V or lower and issue a new START.";
  } else if (data.uv_fault) {
    summary.className = "bad";
    summary.innerText = "Undervoltage fault latched - restore VIN_ADC to at least 2.18 V, then issue a new START.";
  } else if (data.comm_fault) {
    summary.className = "warning";
    summary.innerText = "Recovery fault acknowledged - new START required when conditions are valid.";
  } else if (data.taper_stopped && data.window_v2) {
    summary.className = "warning";
    summary.innerText = "Low-current cutoff - converter disabled. Verify battery before restarting.";
  } else if (data.start_pending) {
    summary.className = "warning";
    summary.innerText = "START pending - checking input and link.";
  } else {
    summary.className = "good";
    summary.innerText = "No active reported input-voltage or communication fault.";
  }
}

let statusRequestPending = false;
function updateStatus()
{
  if (statusRequestPending) return;
  statusRequestPending = true;
  const controller = new AbortController();
  const timeout = setTimeout(() => controller.abort(), 2500);
  fetch("/status", {cache: "no-store", signal: controller.signal})
  .then(r => { if (!r.ok) throw new Error("HTTP status error"); return r.json(); })
  .then(data => {


    ["vin", "vout", "iout", "power", "charging", "mode"].forEach(id => {
      document.getElementById(id).className = "value";
    });
    let ammarLink =
      document.getElementById(
        "ammarLink"
      );


    if (data.ammar_connected)
    {
      ammarLink.innerText =
        "CONNECTED";

      ammarLink.className =
        "value good";
    }
    else
    {
      ammarLink.innerText =
        "DISCONNECTED";

      ammarLink.className =
        "value bad";
    }


    let receiverLink =
      document.getElementById(
        "receiverLink"
      );


    if (data.receiver_connected)
    {
      receiverLink.innerText =
        "CONNECTED";

      receiverLink.className =
        "value good";
    }
    else
    {
      receiverLink.innerText =
        "DISCONNECTED";

      receiverLink.className =
        "value bad";
    }


    let espSend =
      document.getElementById(
        "espSend"
      );


    if (data.esp_send_ok)
    {
      espSend.innerText =
        "QUEUED";

      espSend.className =
        "value good";
    }
    else
    {
      espSend.innerText =
        "---";

      espSend.className =
        "value warning";
    }


    document.getElementById(
      "ammarVoltage"
    ).innerText =
      data.ammar_voltage.toFixed(2)
      + " V";


    document.getElementById(
      "ammarQ"
    ).innerText =
      data.ammar_q.toFixed(2);


    document.getElementById(
      "wptState"
    ).innerText =
      data.wpt_state;


    document.getElementById(
      "ammarTerminal"
    ).innerText =
      data.ammar_log;


    document.getElementById(
      "vin"
    ).innerText =
      data.vin.toFixed(2)
      + " V";


    document.getElementById(
      "vout"
    ).innerText =
      data.vout.toFixed(2)
      + " V";


    document.getElementById(
      "iout"
    ).innerText =
      data.iout.toFixed(2)
      + " A";


    document.getElementById(
      "power"
    ).innerText =
      data.power.toFixed(2)
      + " W";


    let pgood =
      document.getElementById(
        "pgood"
      );


    if (data.pgood)
    {
      pgood.innerText =
        "GOOD";

      pgood.className =
        "value good";
    }
    else
    {
      pgood.innerText =
        "NOT GOOD";

      pgood.className =
        "value bad";
    }


    document.getElementById(
      "charging"
    ).innerText =
      !data.receiver_connected ? "UNKNOWN" :
      data.window_v2 && data.taper_stopped ? "CUTOFF - VERIFY BATTERY" :
      data.start_pending ? "START PENDING" :
      data.charging ? (data.iout >= 0.10 ? "ON - CURRENT FLOW" : "ON - LOW CURRENT") : "OFF";


    if (data.mode == 0)
    {
      document.getElementById(
        "mode"
      ).innerText =
        "OFF";
    }
    else
    {
      document.getElementById(
        "mode"
      ).innerText =
        data.mode + "V";
    }
    renderSafety(data);
  })
  .catch(() => {
    showSafety("ammarLink", "UNKNOWN", "warning");
    showSafety("espSend", "UNKNOWN", "warning");
    ["ammarVoltage", "ammarQ", "wptState"].forEach(id => {
      document.getElementById(id).innerText = "--";
    });
    document.getElementById("ammarTerminal").innerText = "Web connection unavailable";
    renderSafety(null);
  })
  .finally(() => {
    clearTimeout(timeout);
    statusRequestPending = false;
  });
}


setInterval(
  updateStatus,
  1000
);


updateStatus();


</script>

</body>

</html>

)rawliteral";


  server.send(
    200,
    "text/html",
    html
  );
}


// ======================================================
// SELECT MODE
// ======================================================

void handleSelect()
{
  selectedMode =
    server.arg("mode").toInt();


  if (selectedMode == 0)
    chargingRequested = false;


  sendEspNowCommand(0);


  server.send(
    200,
    "text/plain",
    "Mode selected: "
    + getModeName()
  );
}


// ======================================================
// START
// ======================================================

void handleStart()
{
  chargingRequested = true;


  AmmarSerial.println(
    "START"
  );


  sendEspNowCommand(1);


  server.send(
    200,
    "text/plain",
    "Charging requested"
  );
}


// ======================================================
// STOP
// ======================================================

void handleStop()
{
  chargingRequested = false;


  AmmarSerial.println(
    "STOP"
  );


  sendEspNowCommand(2);


  server.send(
    200,
    "text/plain",
    "Charging stopped"
  );
}


// ======================================================
// OVERRIDE
// ======================================================

void handleOverride()
{
  AmmarSerial.println(
    "OVERRIDE"
  );


  server.send(
    200,
    "text/plain",
    "Manual Override Activated"
  );
}


// ======================================================
// STATUS
// ======================================================

void handleStatus()
{
  StatusPacket snapshot = {};
  bool connected = false;
  bool safetyAvailable = false;
  getReceiverSnapshot(snapshot, connected, safetyAvailable);
  float power =
    snapshot.vout
    * snapshot.iout;


  String json = "{";


  json +=
    "\"ammar_connected\":"
    + String(
        ammarConnected()
        ? "true"
        : "false"
      )
    + ",";


  json +=
    "\"receiver_connected\":"
    + String(
        connected
        ? "true"
        : "false"
      )
    + ",";


  json +=
    "\"esp_send_ok\":"
    + String(
        lastEspNowSendOK
        ? "true"
        : "false"
      )
    + ",";


  json +=
    "\"ammar_voltage\":"
    + String(
        ammarVoltage,
        2
      )
    + ",";


  json +=
    "\"ammar_q\":"
    + String(
        ammarQFactor,
        2
      )
    + ",";


  json +=
    "\"wpt_state\":\""
    + getWptState()
    + "\",";


  json +=
    "\"ammar_log\":\""
    + ammarRawLog
    + "\",";


  json +=
    "\"vin\":"
    + String(
        snapshot.vin,
        2
      )
    + ",";


  json +=
    "\"vout\":"
    + String(
        snapshot.vout,
        2
      )
    + ",";


  json +=
    "\"iout\":"
    + String(
        snapshot.iout,
        2
      )
    + ",";


  json +=
    "\"power\":"
    + String(
        power,
        2
      )
    + ",";


  json +=
    "\"pgood\":"
    + String(
        snapshot.pgood
        ? "true"
        : "false"
      )
    + ",";


  json +=
    "\"charging\":"
    + String(
        snapshot.charging
        ? "true"
        : "false"
      )
    + ",";


  json +=
    "\"mode\":"
    + String(
        snapshot.mode
      );


  // Actual receiver fault flags; client treats these as unknown if unavailable.
  json += ",\"safety_available\":" + String(safetyAvailable ? "true" : "false");
  json += ",\"uv_fault\":" + String((snapshot.safetyFlags & SAFETY_UV) ? "true" : "false");
  json += ",\"comm_fault\":" + String((snapshot.safetyFlags & SAFETY_COMM) ? "true" : "false");
  json += ",\"stop_required\":" + String((snapshot.safetyFlags & SAFETY_STOP_REQUIRED) ? "true" : "false");
  json += ",\"rx_link_fresh\":" + String((snapshot.safetyFlags & SAFETY_LINK_FRESH) ? "true" : "false");
  json += ",\"start_pending\":" + String((snapshot.safetyFlags & SAFETY_START_PENDING) ? "true" : "false");
  json += ",\"window_v2\":" + String((snapshot.safetyFlags & SAFETY_WINDOW_V2) ? "true" : "false");
  json += ",\"ov_fault\":" + String((snapshot.safetyFlags & SAFETY_OV) ? "true" : "false");
  json += ",\"taper_stopped\":" + String((snapshot.safetyFlags & SAFETY_TAPER_STOP) ? "true" : "false");
  json += ",\"taper_enabled\":" + String((snapshot.safetyFlags & SAFETY_TAPER_ENABLED) ? "true" : "false");
  json += "}";
  server.sendHeader("Cache-Control", "no-store");


  server.send(
    200,
    "application/json",
    json
  );
}


// ======================================================
// SETUP
// ======================================================

void setup()
{
  // GPIO1 / GPIO3 dedicated to Ammar.
  // USB-UART disconnected during normal operation.

  AmmarSerial.begin(
    9600,
    SERIAL_8N1,
    AMMAR_RX,
    AMMAR_TX
  );


  pinMode(
    WPT_OK_PIN,
    INPUT
  );


  pinMode(
    WPT_FAULT_PIN,
    INPUT
  );


  WiFi.mode(
    WIFI_AP_STA
  );


  WiFi.softAP(
    ssid,
    password,
    ESPNOW_CHANNEL
  );


  esp_wifi_set_channel(
    ESPNOW_CHANNEL,
    WIFI_SECOND_CHAN_NONE
  );


  if (
    esp_now_init()
    != ESP_OK
  )
  {
    return;
  }


  esp_now_register_recv_cb(
    onDataRecv
  );


  esp_now_peer_info_t peerInfo = {};


  memcpy(
    peerInfo.peer_addr,
    receiverMAC,
    6
  );


  peerInfo.channel =
    ESPNOW_CHANNEL;


  peerInfo.ifidx =
    WIFI_IF_STA;


  peerInfo.encrypt =
    false;


  if (
    esp_now_add_peer(
      &peerInfo
    ) != ESP_OK
  )
  {
    return;
  }


  server.on(
    "/",
    handleRoot
  );


  server.on(
    "/select",
    handleSelect
  );


  server.on(
    "/start",
    handleStart
  );


  server.on(
    "/stop",
    handleStop
  );


  server.on(
    "/override",
    handleOverride
  );


  server.on(
    "/status",
    handleStatus
  );


  server.begin();
}


// ======================================================
// LOOP
// ======================================================

void loop()
{
  server.handleClient();

  readAmmarUART();

  // Send the selected mode without repeating START or STOP.
  if (millis() - lastHeartbeat >= HEARTBEAT_INTERVAL)
  {
    lastHeartbeat = millis();
    sendEspNowCommand(0);
  }
}
