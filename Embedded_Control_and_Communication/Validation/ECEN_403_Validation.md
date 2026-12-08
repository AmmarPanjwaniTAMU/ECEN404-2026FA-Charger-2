# ECEN 403 Software Control Validation

Source: Charger 2 Final Report 404 (7).docx — ECEN 403 Validation Plan and Software Control Subsystem Report. Extracted for repository documentation; original measurements and status labels retained.

![Jesse Chukwu’s ECEN 403 validation plan](Evidence/ECEN_403_Jesse_Validation_Plan.png)

### Table 5-1. ECEN 403 Software Control Subsystem Validation Results.

| Validation Test | Expected Result | ECEN 403 Status |
| --- | --- | --- |
| Voltage mode selection | Correct mode selected | Passed |
| GPIO and LED control | Correct output pattern | Passed |
| Local web server | Accessible ESP32 interface | Implemented |
| JSON status endpoint | Return system information | Implemented |
| Voltage command endpoint | Process selected voltage mode | Implemented |
| FlutterFlow application | Display status and user controls | Prototype developed |
| ESP-NOW communication | Wireless data exchange between ESP32s | Further validation required |
| Battery voltage monitoring | Display measured voltage | Pending integration |
| Charging current monitoring | Display measured current | Pending integration |
| Fault detection and failsafe | Detect faults and disable charging | Pending integration |
| Power Management integration | Control actual converter output | Pending integration |

