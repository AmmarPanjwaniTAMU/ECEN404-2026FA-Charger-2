# Hardware and Communication Validation

Source: Charger 2 Final Report 404 (7).docx — ECEN 404 Updates Summary and Final System Report §§4.4–4.5, 5.6.1. Extracted for repository documentation; original measurements and status labels retained.

### Table 5-1. Power Supply Validation Results.

| Parameter | Voltage |
| --- | --- |
| Nominal supply voltage | 3.300 V |
| Measured supply voltage | 3.28495 V |
| Absolute voltage difference | 0.01505 V |
| Percentage error | 0.456% |

![Figure 5-4. Measured 3.3 V Supply Voltage.](Evidence/Measured_3V3_Supply.png)

### Table 4-24. Web Dashboard Telemetry During Receiver Integration Testing.

| Parameter | OFF State | 48 V Mode |
| --- | --- | --- |
| Selected mode | OFF | 48 V |
| Receiver input voltage | 0.00 V | 23.41 V |
| Receiver output voltage | 0.00 V | 51.06 V |
| Output current | 0.00 A | 0.32 A |
| Output power | 0.00 W | 16.15 W |
| PGOOD | GOOD | GOOD |
| Charging status | OFF | ON |
| WPT status | OFF | OFF |

![Figure 4-15. Web Interface Displaying the OFF State.](Evidence/Initial_Web_OFF.png)

![Figure 4-16. Web Interface Displaying the 48 V Charging Mode.](Evidence/Initial_Web_48V.png)

![Figure 4-17. Updated Web Dashboard Displaying the OFF State.](Evidence/Updated_Web_OFF.png)

![Figure 4-18. Receiver Telemetry During 48 V Charging Mode Testing.](Evidence/Receiver_Telemetry_48V.png)

### Table 4-X. Base Station Communication and Web Interface Validation Results.

| Validation Test | Expected Result | Observed Result | Status |
| --- | --- | --- | --- |
| Custom PCB programming | Successful firmware upload | Both ESP32s programmed | PASS |
| ESP-NOW communication | Successful packet exchange | Commands received | PASS |
| Voltage mode selection | Correct voltage profile | Four modes supported | PASS |
| UART communication | Exchange serial data | Communication established | PASS |
| Local web server | Accessible dashboard | Website accessible | PASS |
| Receiver telemetry | Display electrical measurements | VIN, VOUT and IOUT displayed | PASS |
| Communication responsiveness | No noticeable lag | Lag resolved after firmware changes | PASS |

### Table 5-33. Hardware and Communication Integration Validation Results.

| Validation Test | Expected Result | Observed Result | Status |
| --- | --- | --- | --- |
| Custom PCB programming | Successful firmware upload | Both ESP32s programmed | PASS |
| PCB voltage regulation | Approximately 3.3 V | 3.28495 V measured | PASS |
| ESP-NOW communication | Successful packet exchange | Commands received | PASS |
| Voltage mode selection | Correct voltage profile | Four modes supported | PASS |
| UART communication | Exchange serial data | Communication established | PASS |
| Local web server | Accessible dashboard | Website accessible | PASS |
| Receiver telemetry | Display electrical measurements | VIN, VOUT and IOUT displayed | PASS |
| Communication responsiveness | No noticeable lag | Lag resolved after firmware changes | PASS |
| STOP command | RUN_CTRL HIGH | Approximately 3.2 V | PASS |

