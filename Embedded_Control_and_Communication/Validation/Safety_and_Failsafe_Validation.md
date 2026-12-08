# Safety and Failsafe Validation

Source: Charger 2 Final Report 404 (7).docx — ECEN 404 Final System Report §§5.5, 5.6.3. Extracted for repository documentation; original measurements and status labels retained.

### Table 5-14. RUN_CTRL Converter Control Logic.

| Operating Condition | GPIO27 State | Expected Signal Voltage | Converter State |
| --- | --- | --- | --- |
| OFF | HIGH | ≈ 3.3 V | Disabled |
| Valid START | LOW | ≈ 0 V | Enabled |
| STOP | HIGH | ≈ 3.3 V | Disabled |
| Fault detected | HIGH | ≈ 3.3 V | Disabled |

### Communication loss testing

Communication loss testing was performed by interrupting the wireless connection between the transmitter and receiver ESP32 microcontrollers. The receiver firmware was evaluated for its ability to detect the communication timeout, disable the converter, and prevent unintended restart.

The fault recovery sequence was also evaluated to verify that restoring wireless communication alone would not automatically resume charging. This protection mechanism supports the critical fault detection and failsafe requirements defined in Sections 3.2.5.1.1.1 and 3.2.5.1.2 of the Functional System Requirements document.

### Table 5-26. Input Voltage Protection Thresholds and Converter Response.

| Input Voltage | Operating Condition | RUN_CTRL Response | Converter Operation |
| --- | --- | --- | --- |
| Below 19 V | Undervoltage | HIGH | Disabled |
| 19–27 V | Acceptable voltage | Depends on charging command and other safety checks | Operation permitted |
| Above 27 V | Overvoltage | HIGH | Disabled |

### Table 5-27. Input Voltage Protection Test Conditions.

| Simulated VIN | Calculated ADC Input | Expected Condition | Expected RUN_CTRL | Expected Response |
| --- | --- | --- | --- | --- |
| 18 V | 1.960 V | Undervoltage | HIGH | Shutdown |
| 19 V | 2.069 V | Lower limit | Command dependent | Operation permitted |
| 24 V | 2.614 V | Normal | Command dependent | Operation permitted |
| 27 V | 2.941 V | Upper limit | Command dependent | Operation permitted |
| 28 V | 3.050 V | Overvoltage | HIGH | Shutdown |

### Table 5-28. Developed Charging Completion Qualification Parameters.

| Qualification Condition | Configured Value | Purpose |
| --- | --- | --- |
| Charging current established | At least 0.20 A for 3 seconds | Prevent premature cutoff |
| Output voltage qualification | Within target voltage window for 10 seconds | Identify constant-voltage operation |
| Low-current threshold | Below 0.10 A | Identify current tapering |
| Low-current duration | 30 seconds | Prevent shutdown from temporary fluctuations |

### Table 5-29. Charging Completion Voltage Qualification Adjustment.

| Parameter | Original Configuration | Revised Configuration |
| --- | --- | --- |
| Voltage tolerance | ±0.30 V | ±0.60 V |
| Lower voltage limit | 41.116 V | 40.816 V |
| Upper voltage limit | 41.716 V | 42.016 V |

### Table 5-30. Low-Current Cutoff Bench Test Results.

| Test Stage | Current | Duration | Test Result |
| --- | --- | --- | --- |
| Establish charging | 0.50 A | 15 seconds | PASS |
| Simulate current tapering | Approximately 0.05 A | At least 30 seconds | PASS |
| Completion qualification | Below 0.10 A | Qualification satisfied | PASS |
| Converter shutdown | Approximately 0 A | After cutoff | PASS |

### Table 5-31. BIT Diagnostic Conditions and System Responses.

| Detected Condition | Trigger | System Response | Reported Condition |
| --- | --- | --- | --- |
| Communication loss | No valid packet for 3000 ms | Disable converter | Communication fault |
| Undervoltage | VIN below 19 V | Disable converter | Input undervoltage |
| Overvoltage | VIN above 27 V | Disable converter | Input overvoltage |
| Low output current | IOUT below 0.10 A | Evaluate completion conditions | Low current |
| Charging completion | Completion conditions satisfied | Disable converter | Charging terminated |
| Invalid restart | Recovery conditions not satisfied | Reject START | START rejected |

### Diagnostic messages (as reproduced in report)

```text
===== COMMUNICATION LOSS FAULT =====
No valid transmitter packet for 3000 ms
RUN_CTRL HIGH
Reconnect, press STOP, then START.

START REJECTED: restore link and press STOP first.
```

### Table 5-35. Safety and Failsafe Validation Summary.

| Validation Test | Success Criteria | Implementation | Status |
| --- | --- | --- | --- |
| Communication loss | Disable converter after timeout | 3000 ms timeout | Implemented |
| Undervoltage | Disable below 19 V | VIN protection logic | Implemented |
| Overvoltage | Disable above 27 V | VIN protection logic | Implemented |
| Low-current cutoff | Terminate charging when qualified | 0.10 A threshold | PASS |
| Fault recovery | Prevent automatic restart | STOP followed by START | Implemented |
| BIT reporting | Generate fault information | Serial diagnostics | Implemented |
| Manual shutdown | Disable converter after STOP | RUN_CTRL HIGH | PASS |

