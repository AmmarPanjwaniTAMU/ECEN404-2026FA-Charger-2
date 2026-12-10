// --- PIN DEFINITIONS ---
// Analog Sensing Pins
const int VSENSE_PIN = A0;   
const int ISENSE_PIN = A1;   
const int QFACTOR_PIN = A2;  

// Gate Driver Control Pins
const int VPULSE_PIN = 11;     // Timer2 Channel A
const int VSD_PIN = 8;         // IR2104 'SD' (Shutdown) Pin

// Interlock Pins
const int INTERLOCK_SENSE = 4; // Detects the bridge to GND
const int INTERLOCK_GND = 5;   // Localized ground for the bridge
const int VOLTAGE_OVERRIDE_PIN = 6; 

// --- SENSOR CALIBRATION CONSTANTS ---
const float VREF = 5.0; 
const float ADC_MAX = 1023.0;
const float CURRENT_SENSOR_SENSITIVITY = 1.0; 

// --- NEW FAULT CUTOFF LIMITS ---
const float VOLTAGE_MAX = 2.5;       
const float VOLTAGE_MIN = 2.15;       
const float CURRENT_MAX = 100.0;        
const float Q_FACTOR_MAX = 2.5
;  
const float Q_FACTOR_MIN = 1.95;  

// --- VARIABLES ---
float realVoltage = 0.0;
float realCurrent = 0.0;
float realQFactor = 0.0;
bool faultDetected = false; 
bool shutdownActive = true; 

// --- FREQUENCY CONTROL ---
uint32_t targetFrequency = 96000; 

// --- TIMING CONTROL ---
unsigned long previousMillis = 0;
const long interval = 2500; // 2.5 seconds

void setFrequency(uint32_t freqHz) {
  if (freqHz < 31500) return; 
  
  uint32_t topValue = (16000000UL / (2 * freqHz)) - 1;
  if (topValue > 255) topValue = 255;
  
  noInterrupts();
  TCCR2A = 0; 
  TCCR2B = 0;
  
  TCCR2A |= (1 << COM2A0) | (1 << WGM21); 
  OCR2A = topValue;                       
  TCCR2B |= (1 << CS20);                  
  interrupts();
}

void setup() {
  Serial.begin(9600);
  
  pinMode(INTERLOCK_GND, OUTPUT);
  digitalWrite(INTERLOCK_GND, LOW); 
  pinMode(INTERLOCK_SENSE, INPUT_PULLUP); 
  pinMode(VOLTAGE_OVERRIDE_PIN, INPUT); 
  
  pinMode(VSD_PIN, OUTPUT);
  pinMode(VPULSE_PIN, OUTPUT);
  digitalWrite(VSD_PIN, LOW); // Start with power off

  setFrequency(targetFrequency);
  
  Serial.println("System Initialized.");
}

void loop() {
  // --- 1. HARDWARE INTERLOCK & FAULT LATCH LOGIC ---
  bool interlockSafe = (digitalRead(INTERLOCK_SENSE) == LOW);

  if (!interlockSafe) {
    // Interlock removed: Force shutdown and USE AS RESET SWITCH
    digitalWrite(VSD_PIN, LOW);
    faultDetected = false; 
    shutdownActive = true;
  } 
  else if (faultDetected) {
    // Fault latched: KEEP off until interlock is toggled
    digitalWrite(VSD_PIN, LOW);
    shutdownActive = true;
  } 
  else {
    // Safe & Connected: Turn ON gate driver
    digitalWrite(VSD_PIN, HIGH);
    shutdownActive = false;
  }

  // --- 2. SENSOR & SERIAL LOOP (Every 2.5 Seconds) ---
  unsigned long currentMillis = millis();
  
  if (currentMillis - previousMillis >= interval) {
    previousMillis = currentMillis; 

    // Read raw values
    int rawV = analogRead(VSENSE_PIN);
    int rawI = analogRead(ISENSE_PIN);
    int rawQ = analogRead(QFACTOR_PIN);

    // Convert to real numbers
    realVoltage = (rawV * VREF) / ADC_MAX;
    realCurrent = ((rawI * VREF) / ADC_MAX) / CURRENT_SENSOR_SENSITIVITY;
    realQFactor = (rawQ * VREF) / ADC_MAX; 

    // --- 3. ACTIVE FAULT CHECK ---
    if (!shutdownActive) {
      bool vFault = (realVoltage < VOLTAGE_MIN || realVoltage > VOLTAGE_MAX);
      bool qFault = (realQFactor < Q_FACTOR_MIN || realQFactor > Q_FACTOR_MAX);
      
      if (vFault || qFault) {
         faultDetected = true;         // Latch the fault
         digitalWrite(VSD_PIN, LOW);   // Shut down immediately
         shutdownActive = true;
      }
    }

    // --- 4. MINIMAL OUTPUT FORMAT & FAULT WARNING ---
    Serial.print("V: "); 
    Serial.print(realVoltage, 2); 
    Serial.print(" | Q: "); 
    Serial.print(realQFactor, 2);
    
    // Append the warning message on the same line if a fault is active
    if (faultDetected) {
      Serial.println(" | FAULT: V/Q LIMIT EXCEEDED. PLEASE RESET.");
    } else {
      Serial.println(); // Just end the line normally
    }
  }
}
