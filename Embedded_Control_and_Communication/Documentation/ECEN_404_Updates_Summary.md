# ECEN 404 Embedded Communication Updates

Source: Charger 2 Final Report 404 (7).docx, revision dated 7 December 2026. Extracted from the team report; original results and limitations retained. This is documentation, not a replacement for the team final report.

## 5. 		Embedded Communication

### 5.1. 	Introduction

During ECEN 403, the Embedded Communication subsystem was developed using ESP32 development boards, GPIO-based voltage selection, initial ESP-NOW communication, and a FlutterFlow mobile application prototype. Although these implementations demonstrated basic control functionality, additional hardware and software development was required to support integration with the remaining subsystems.

The primary objectives for ECEN 404 were to replace the development boards with custom PCBs, establish reliable bidirectional wireless communication, implement converter voltage control, improve the user interface, and develop electrical monitoring and protection mechanisms.

These modifications were necessary to transition the subsystem from an independent prototype into an integrated embedded controller for the wireless scooter charging system.

### 5.2 Hardware Modifications.

#### 5.2.1 Custom ESP32 PCB Development

The ESP32 development boards utilized during ECEN 403 were replaced with two custom PCBs designed in Altium Designer. Both boards utilized the ESP32-WROOM-32E microcontroller module but were designed for different subsystem responsibilities.

The transmitter PCB incorporated a 5 V to 3.3 V voltage regulation circuit, UART programming connections, boot and reset circuitry, and connections for the Power Transmission subsystem.

The receiver PCB incorporated dedicated analog measurement inputs, a DAC voltage control output, a converter enable and disable signal, and a power-good status input. Unlike the transmitter PCB, the receiver PCB receives its regulated 3.3 V supply directly from the Power Management subsystem.

Both PCBs were implemented using two-layer designs with ground planes, accessible test points, and antenna clearance considerations.

![Report Figure 1709](Diagrams/Report_Figure_1709.png)

*Figure 5-1. Transmitter ESP32 PCB 3D Model.*

![Report Figure 1710](Diagrams/Report_Figure_1710.png)

*Figure 5-2. Receiver ESP32 PCB 3D Model.*

#### 5.2.2 PCB Assembly and Troubleshooting

Following the completion of the Altium schematic and PCB layout designs, both the transmitter and receiver PCBs were fabricated and assembled. The ESP32-WROOM-32E modules, resistors, capacitors, connectors, push buttons, and transmitter voltage regulation components were soldered onto their respective boards.

After assembly, hardware testing was performed to verify power supply operation, electrical connectivity, programming functionality, and communication between the two microcontrollers. These tests were necessary to identify potential hardware issues before integration with the remaining subsystems.

![Report Figure 1714](Diagrams/Report_Figure_1714.png)

*Figure 5-3. Assembled Receiver PCB (Left) and Transmitter PCB (Right).*

*Figure 5-3 shows the fabricated and assembled transmitter and receiver PCBs. Both boards maintain the component placement and connector arrangements established during the Altium design process. The assembled boards also preserve the antenna clearance by positioning the ESP32 modules along the edge of each PCB.*

The completion of these custom PCBs allowed the subsystem to transition away from the development boards used during initial prototyping and provided dedicated electrical interfaces for full system integration.

Power Supply Validation

Before programming and integrating the ESP32 microcontrollers, the 3.3 V power supply was tested using a Fluke 8846A precision digital multimeter. This measurement was performed to verify that the supply voltage was close to the nominal operating voltage required by the embedded controller.

![Report Figure 1719](Diagrams/Report_Figure_1719.png)

*Figure 5-4. Measured 3.3 V Supply Voltage.*

| Parameter | Voltage |
| --- | --- |
| Nominal supply voltage | 3.300 V |
| Measured supply voltage | 3.28495 V |
| Absolute voltage difference | 0.01505 V |
| Percentage error | 0.456% |

*Table 5-1. Power Supply Validation Results.*

![Report Figure 1722](Diagrams/Report_Figure_1722.png)

The measured supply voltage of 3.28495 V resulted in a percentage error of approximately 0.456% relative to the nominal 3.3 V supply. This measurement confirmed that the supply voltage was within 1% of its nominal value under the tested conditions.

Hardware Troubleshooting and Corrective Actions

During initial hardware testing, several issues were encountered involving voltage regulation, firmware programming, and electrical connections. These issues required additional troubleshooting before the custom PCBs could be integrated into the charging system.

The power supply circuitry was investigated by measuring the supply voltage, checking resistor values, inspecting solder connections, and replacing the voltage regulator during troubleshooting.

Additional programming difficulties were encountered when attempting to upload firmware to the ESP32. The GPIO0 boot signal, EN reset signal, UART connections, and solder joints were inspected to identify the cause of the programming failure.

Reflowing the solder connections around the ESP32 module resolved the programming issue and allowed firmware to be successfully uploaded. This process demonstrated the importance of hardware test points, proper soldering techniques, and individual circuit validation before full system integration.

| Hardware Issue | Corrective Action |
| --- | --- |
| Supply voltage deviation | Measured supply and inspected regulator circuitry |
| Voltage regulation issues | Replaced voltage regulator during troubleshooting |
| ESP32 programming failure | Investigated GPIO0, EN and UART connections |
| Poor solder connections | Reflowed ESP32 solder joints |
| Firmware upload failure | Successfully uploaded firmware following hardware rework |

*Table 5-2. Hardware Troubleshooting and Corrective Actions.*

### 5.3. Firmware Modifications

#### 5.3.1 Wireless Communication Improvements

The initial ESP-NOW implementation developed during ECEN 403 was expanded to support bidirectional communication between the transmitter and receiver ESP32s.

The transmitter firmware was modified to transmit voltage selections and charging commands, while the receiver firmware was developed to return electrical measurements, charging status, and fault information. Periodic packet transmission was also incorporated to support communication loss detection.

UART communication was introduced between the transmitter ESP32 and the Power Transmission subsystem to replace the initially planned GPIO-based communication interface. This allowed additional subsystem information to be displayed through the user interface without requiring another PCB redesign.

#### 5.3.2 Transition from Mobile Application to Website

The FlutterFlow mobile application developed during ECEN 403 was replaced with a locally hosted web interface during ECEN 404. The website eliminated the need for a separately installed mobile application and allowed users to access the charging controls through a standard web browser.

The transmitter ESP32 operates as a local Wi-Fi access point and web server. The updated interface supports voltage selection, charging initiation and termination, electrical measurements, subsystem status, and fault notifications.

The website was also expanded to combine information from both the Power Transmission and Power Management subsystems into a single dashboard.

#### 5.3.3 Voltage Control and Measurement Improvements

The original GPIO-based voltage selection method was replaced with DAC-based analog voltage control to support the LTC3779 power converter. The receiver ESP32 firmware was updated to generate calibrated analog output voltages corresponding to nominal battery selections of 36 V, 48 V, 52 V, and 60 V.

ADC-based monitoring was implemented to measure the input voltage, output voltage, and output current of the Power Management subsystem. Calibration adjustments were made during integration to improve measurement accuracy and account for differences between theoretical and experimental readings.

Detailed calibration procedures and experimental converter output measurements are presented in Section 5 of the ECEN 404 Final System Report.

#### 5.3.4 Safety and Failsafe Improvements

Additional protection mechanisms were incorporated into the receiver firmware during ECEN 404. These included communication loss detection, undervoltage protection, overvoltage protection, low-current charging completion detection, and controlled fault recovery.

The receiver firmware was configured to disable converter operation when communication was interrupted for 3000 ms or when the input voltage fell outside the permitted operating range of 19 V to 27 V.

Charging completion logic was also developed to disable the converter when the output current dropped below approximately 0.10 A after the applicable charging conditions were satisfied.

Diagnostic messages and fault notifications were incorporated to assist with troubleshooting and system monitoring. These additions improved the functionality of the embedded controller compared with the original ECEN 403 prototype.

