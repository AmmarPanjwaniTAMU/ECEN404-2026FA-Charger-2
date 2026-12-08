# ECEN 404 Embedded Control and Communication Integration

Source: Charger 2 Final Report 404 (7).docx, revision dated 7 December 2026. Extracted from the team report; original results and limitations retained. This is documentation, not a replacement for the team final report.

Embedded-controller sections 4, 5 (excluding the teammate-owned power management hardware design subsection), and 8.3. Native Word equations may require the original report.

## 4. 		Base Station Integration – ESP32 and Power Transmitter

### 4.1	Introduction

The integration between the base station ESP32 and the Power Transmission subsystem was necessary to establish communication between the user interface and the wireless power transmission hardware.

The ESP32 serves as the central communication controller within the base station, while the Arduino UNO manages the Power Transmission subsystem. During ECEN 404, the communication interface was modified from the originally planned GPIO-based approach to UART serial communication to support additional electrical measurements and system status information.

This integration allows Power Transmission information to be displayed alongside receiver-side charging measurements through a centralized web interface.

### 4.2	Hardware and Serial Interface

#### 4.2.1 Transmitter PCB Design

The transmitter PCB was designed in Altium Designer to function as the primary user interface and communication controller within the charging dock. The board utilizes an ESP32-WROOM-32E module to host the local web interface, process user-selected charging modes, transmit commands to the receiver ESP32, and receive system status information.

The schematic was designed to incorporate power regulation, programming circuitry, general-purpose input and output connections, and hardware test points. These components allow the transmitter controller to operate independently while providing the necessary connections for integration with the Power Transmission subsystem.

The transmitter PCB replaces the ESP32 development board used during initial prototyping, providing a more compact and dedicated hardware implementation for the final charging system.

![Transmitter Schematic](Diagrams/Transmitter_Schematic.png)

*Figure 4-2. Transmitter PCB Schematic in Altium Designer.*

The transmitter schematic shown in Figure 4-2 consists of four primary functional circuits: power regulation, microcontroller programming and reset, subsystem interfacing, and hardware test points.

Power Regulation Circuit

The transmitter PCB receives a 5 V auxiliary supply through connector J2. The TLV62569DBVR synchronous buck converter (U2) steps this input down to approximately 3.3 V to supply the ESP32 microcontroller.

The converter circuit utilizes a 2.2 µH inductor, input and output capacitors, and a feedback resistor network consisting of R5 (453 kΩ) and R6 (100 kΩ). The feedback network determines the regulated output voltage. Additional 100 nF and 10 µF decoupling capacitors are connected to the 3.3 V supply to reduce voltage fluctuations and electrical noise.

Programming and Reset Circuitry

Two push buttons were incorporated to support programming and resetting the ESP32. SW1 controls GPIO0, allowing the microcontroller to enter its programming mode, while SW2 controls the EN pin to reset the microcontroller. Both signals utilize 10 kΩ pull-up resistors.

A three-pin UART header (J3) provides access to the ESP32 transmit, receive, and ground connections. This allows firmware to be uploaded using an external USB-to-UART programmer and supports serial debugging during development.

Subsystem Interface

Connector J2 provides the electrical interface between the transmitter controller and the Power Transmission subsystem. In addition to auxiliary power and ground, the connector provides WPT_OK and WPT_FAULT signals.

The WPT_OK signal is connected to GPIO35, while WPT_FAULT is connected to GPIO34. Both inputs incorporate 1 kΩ series resistors, 10 kΩ pull-down resistors, and 100 nF capacitors. These components provide defined default input states and help filter electrical noise.

Hardware Test Points

Seven test points were incorporated into the schematic to simplify hardware validation and troubleshooting. These provide direct access to the supply voltages, ground, enable signal, boot signal, and wireless power transfer status signals.

![Report Figure 1906](Diagrams/Report_Figure_1906.png)

The calculated output voltage of 3.318 V closely matches the required nominal 3.3 V supply for the ESP32 microcontroller.

| Connector | Pin | Signal | Function |
| --- | --- | --- | --- |
| J2 | 1 | 5V_AUX | Auxiliary power input |
| J2 | 2 | GND | Common ground |
| J2 | 3 | WPT_OK | Power transfer status |
| J2 | 4 | WPT_FAULT | Power transfer fault |
| J2 | 5 | SPARE | Reserved connection |
| J3 | 1 | ESP_TX0 | UART transmit |
| J3 | 2 | ESP_RX0 | UART receive |
| J3 | 3 | GND | Common ground |

*Table 4-2. Transmitter PCB Interface Pin Assignments.*

| Test Point | Signal | Purpose |
| --- | --- | --- |
| TP1 | 5V_AUX | Verify input supply |
| TP2 | 3V3 | Verify regulated output |
| TP3 | GND | Measurement reference |
| TP4 | EN | Reset and enable testing |
| TP5 | GPIO0_BOOT | Programming mode testing |
| TP6 | WPT_OK | Power transfer status testing |
| TP7 | WPT_FAULT | Fault signal testing |

*Table 4-3. Transmitter PCB Test Point Assignments.*

![Transmitter Layout](Diagrams/Transmitter_Layout.png)

*Figure 4-3. Transmitter PCB Layout in Altium Designer.*

PCB Layout and Routing

The transmitter PCB was implemented using a two-layer design in Altium Designer. The red traces represent the top copper layer, while the blue region represents the bottom copper layer.

The power regulation circuitry was positioned near the auxiliary power input connector (J2). The TLV62569 buck converter, inductor, feedback resistors, and associated capacitors were grouped together to minimize routing distances within the switching regulator circuit.

Wider copper traces were used for power distribution, while smaller traces were used for digital communication and control signals. A ground plane was incorporated to provide a common ground reference and reduce electrical noise.

The ESP32 module was positioned along the right edge of the PCB, with its antenna extending beyond the board outline. This placement reduces interference from surrounding copper and components, supporting wireless communication between the transmitter and receiver.

The WPT_OK and WPT_FAULT signal conditioning components were placed near the corresponding ESP32 input pins. The programming header, boot and reset buttons, and seven test points were positioned to remain accessible during hardware testing and troubleshooting.

This layout provides a dedicated hardware platform for integrating the embedded controller with the Power Transmission subsystem.

| Design Consideration | Purpose |
| --- | --- |
| Two-layer PCB | Simplifies fabrication and routing |
| Ground plane | Provides a common ground reference |
| Wider power traces | Reduces power distribution resistance |
| Antenna placement | Reduces interference with wireless communication |
| Grouped regulator components | Minimizes switching circuit routing distances |
| Accessible test points | Simplifies measurements and troubleshooting |
| Edge-mounted connectors | Improves accessibility during integration |

*Table 4-4. Transmitter PCB Layout Design Considerations.*

![Transmitter 3D](Diagrams/Transmitter_3D.png)

*Figure 4-4. Three-Dimensional Model of the Transmitter PCB.*

The three-dimensional rendering shown in Figure 4-4 provides a physical representation of the transmitter PCB before fabrication and assembly. The model allows for visual inspection of component footprints, connector placement, solder pads, silkscreen labels, and the overall board geometry.

The placement of the ESP32 footprint along the edge of the PCB allows its antenna to extend beyond the board. Additionally, the placement of connectors and test points provides accessibility for programming, electrical measurements, and subsystem integration.

#### 4.2.2 UART Hardware Interface

The UART communication interface was established using GPIO1 and GPIO3 of the transmitter ESP32. The transmit connection of each controller was connected to the receive connection of the opposing controller, with a common ground reference between both devices.

The Arduino UNO periodically transmitted voltage and quality factor measurements as formatted text messages. The ESP32 processed the received information and stored the latest measurements for display on the web interface.

| Arduino UNO | Transmitter ESP32 | Direction | Function |
| --- | --- | --- | --- |
| TX | GPIO3 (RX) | Arduino → ESP32 | Measurement data |
| RX | GPIO1 (TX) | ESP32 → Arduino | Control communication |
| GND | GND | Common | Ground reference |

*Table 4-16. UART Communication Interface Connections.*

### 4.3	Communication Protocol and Control Logic

The transmitter ESP32 was integrated with the Arduino UNO utilized by the Power Transmission subsystem to allow communication between the two controllers. The initial hardware design incorporated GPIO signals for monitoring wireless power transfer status. However, during system integration, additional communication capabilities were required to display electrical measurements from the Power Transmission subsystem on the user interface.

Universal Asynchronous Receiver-Transmitter (UART) communication was selected to support the exchange of additional information without requiring a redesign of the transmitter PCB. The existing UART programming connections on the ESP32 were repurposed to communicate with the Arduino UNO.

This implementation allowed power transmission measurements, including voltage and quality factor, to be received by the transmitter ESP32 and displayed alongside receiver-side charging information on the web interface.

![Integrated Communication Architecture](Diagrams/Integrated_Communication_Architecture.png)

*Figure 4-13. Integrated UART, ESP-NOW, and Web Interface Communication Architecture.*

#### 4.3.1 Communication Challenges.

During initial integration, communication between the Arduino UNO and transmitter ESP32 introduced performance issues that affected the responsiveness of the web interface and wireless communication.

One issue resulted from the ESP32 utilizing GPIO1 and GPIO3 for both firmware programming and communication with the Arduino UNO. Keeping the external USB-to-UART programming adapter connected while communicating with the Arduino introduced conflicting serial communication signals.

Another issue was identified in the firmware's serial data processing method. The initial implementation utilized the readStringUntil() function, which could block firmware execution while waiting for a complete message or timeout. This delayed other firmware operations, including web server request handling.

These issues demonstrated the importance of managing multiple communication interfaces concurrently within the embedded system.

#### 4.3.2 Corrective Actions and Firmware Optimization

To resolve the serial communication conflict, the external USB-to-UART programming adapter was disconnected during normal system operation. The existing UART connections were then utilized for communication with the Arduino UNO.

The firmware was also modified to implement non-blocking serial data processing. Instead of waiting for a complete message, the ESP32 reads available characters and stores them in a temporary buffer. Once a complete message is received, the firmware processes the information and updates the stored measurement values.

The web interface retrieves the latest stored values without waiting for additional serial data. This allows UART communication, ESP-NOW communication, and web server operations to function concurrently.

Following these modifications, communication testing confirmed that the three interfaces could operate together without noticeable lag.

| Identified Issue | Implemented Solution | Observed Result |
| --- | --- | --- |
| Shared UART programming pins | Disconnected programming adapter during operation | Reduced serial communication conflicts |
| Blocking serial function | Implemented non-blocking character processing | Improved firmware responsiveness |
| Delayed webpage updates | Stored latest complete measurement values | Improved webpage responsiveness |
| Concurrent communication delays | Optimized UART and web server processing | UART, ESP-NOW and webpage operated together without noticeable lag |

*Table 4-17. Communication Integration Issues and Corrective Actions.*

The successful integration of UART and ESP-NOW communication allowed the transmitter ESP32 to collect information from both the Power Transmission and Power Management subsystems. This provided a centralized monitoring interface while maintaining wireless communication between the charging dock and scooter-mounted receiver.

The final implementation eliminated the noticeable communication delays observed during initial integration and allowed the system to support concurrent user interaction, measurement updates, and charging control.

### 4.4 	Website UI Integration

During ECEN 403, a mobile application prototype was developed using FlutterFlow to provide user interaction with the wireless charging system. During ECEN 404, this approach was replaced with a web-based interface hosted directly on the transmitter ESP32.

The transition to a web-based interface eliminated the need to install a dedicated mobile application and reduced compatibility issues associated with Bluetooth connectivity and mobile operating systems.

The final web interface allows users to select charging voltages, initiate and terminate charging, monitor electrical measurements, and view system status and fault notifications. The interface also provides a centralized location for displaying information received from the Power Transmission and Power Management subsystems.

#### 4.4.1 Local Wi-Fi and Web Server

The transmitter ESP32 was configured to operate as a local wireless access point and web server. Users can connect a smartphone or computer directly to the ESP32 wireless network and access the charging dashboard through a standard web browser.

The webpage was developed using HTML, CSS, and JavaScript and incorporated into the transmitter firmware. HTML defines the webpage structure, CSS controls its visual appearance, and JavaScript manages user interaction and periodic status updates.

The web server processes incoming user requests and communicates the corresponding charging commands to the receiver ESP32 through ESP-NOW. Electrical measurements received from the receiver are stored by the transmitter and provided to the webpage for display.

This architecture allows the charging system to operate independently without requiring an external router, internet connection, or cloud-based service.

| Technology | Application |
| --- | --- |
| HTML | Webpage structure |
| CSS | Visual appearance and layout |
| JavaScript | User interaction and status updates |
| HTTP | Webpage requests and responses |
| JSON | Structured system information |
| Local Wi-Fi | User connection to the transmitter |
| ESP-NOW | Communication between ESP32 controllers |

*Table 4-22. Web Interface Technologies and Applications.*

#### 4.4.2 User Control and Monitoring

The web interface was designed to provide users with a straightforward method of controlling the wireless charging system. Four voltage selection buttons allow users to configure the charger for nominal scooter battery voltages of 36 V, 48 V, 52 V, and 60 V.

Separate START and STOP controls allow the user to initiate or terminate charging. These commands are processed by the transmitter ESP32 and transmitted to the receiver ESP32, which controls the Power Management subsystem.

The dashboard also displays electrical measurements and operating conditions, allowing users to monitor charging performance and identify abnormal conditions without requiring direct access to the embedded hardware or Arduino serial monitor.

![Report Figure 1973](Diagrams/Report_Figure_1973.png)

*Figure 4-15. Web Interface Displaying the OFF State.*

![Report Figure 1974](Diagrams/Report_Figure_1974.png)

*Figure 4-16. Web Interface Displaying the 48 V Charging Mode.*

Figures 4-15 and 4-16 demonstrate the functionality of the web interface during initial integration testing. The interface responds to user-selected operating modes and displays the corresponding system status. These initial tests established the foundation for incorporating actual electrical measurements and fault notifications during full system integration.

| Dashboard Feature | Function | Information Source |
| --- | --- | --- |
| Voltage selection | Select battery profile | User |
| START | Request charging | User |
| STOP | Terminate charging | User |
| Input voltage | Monitor converter input | Receiver ESP32 |
| Output voltage | Monitor charging voltage | Receiver ESP32 |
| Output current | Monitor charging current | Receiver ESP32 |
| Transmission voltage | Monitor power transmission | Arduino UNO |
| Quality factor | Monitor transmission conditions | Arduino UNO |
| Charging status | Display operating state | Receiver ESP32 |
| Fault notifications | Display abnormal conditions | Embedded firmware |

*Table 4-23. Web Interface Control and Monitoring Function*

#### 4.4.3 Real-Time Telemetry and Status Updates

Periodic status updates were incorporated into the web interface to provide users with updated electrical measurements without requiring manual webpage refreshes.

The receiver ESP32 continuously acquires voltage and current measurements and transmits the processed information to the transmitter ESP32. The transmitter stores the latest received measurements and makes them available to the web interface.

Additional firmware improvements were implemented to maintain webpage responsiveness while simultaneously processing UART and ESP-NOW communication. These improvements allowed the dashboard to serve as the primary monitoring interface during integrated system testing.

The completed web interface supports the User Voltage Controller and App Charge Monitor requirements defined in Sections 3.2.1.2 and 3.2.1.3 of the Functional System Requirements document.

![Report Figure 1991](Diagrams/Report_Figure_1991.png)

*Figure 4-17. Updated Web Dashboard Displaying the OFF State.*

*Figure 4-17 shows the updated web interface with separate monitoring sections for the Power Transmission and Power Management subsystems. The receiver monitoring section displays input voltage, output voltage, output current, output power, converter status, charging state, and the selected voltage mode. During this test, charging was disabled and the displayed electrical measurements were zero.*

![Report Figure 1993](Diagrams/Report_Figure_1993.png)

*Figure 4-18. Receiver Telemetry During 48 V Charging Mode Testing.*

*Figure 4-18 demonstrates the integration of the web interface with the receiver ESP32 and Power Management subsystem during 48 V charging mode testing. The receiver reported an input voltage of 23.41 V, an output voltage of 51.06 V, and an output current of approximately 0.32 A.*

The displayed measurements demonstrate the wireless transfer of receiver-side telemetry to the transmitter ESP32 and its subsequent presentation through the local web interface.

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

*Table 4-24. Web Dashboard Telemetry During Receiver Integration Testing.*

The output power displayed on the web interface was calculated using the receiver output voltage and output current according to the following relationship:

![Report Figure 2001](Diagrams/Report_Figure_2001.png)

The calculated output power of approximately 16.34 W is close to the displayed value of 16.15 W. The small difference is consistent with rounding of the displayed current measurement. This test demonstrates the functionality of electrical telemetry and output power monitoring through the web interface.

### 4.5	Integrated Testing and Verification

Integration testing was conducted to verify communication between the transmitter ESP32, the Arduino UNO, and the web interface. The primary objectives were to ensure successful serial communication, reliable processing of user commands, accurate transmission of system information, and responsive webpage updates.

Following the hardware and firmware modifications discussed in the previous sections, the communication interfaces were evaluated while operating concurrently. The results demonstrated that the transmitter ESP32 could communicate with the Power Transmission subsystem while maintaining wireless communication with the receiver ESP32 and supporting user interaction through the web interface.

| Validation Test | Expected Result | Observed Result | Status |
| --- | --- | --- | --- |
| Custom PCB programming | Successful firmware upload | Both ESP32s programmed | PASS |
| ESP-NOW communication | Successful packet exchange | Commands received | PASS |
| Voltage mode selection | Correct voltage profile | Four modes supported | PASS |
| UART communication | Exchange serial data | Communication established | PASS |
| Local web server | Accessible dashboard | Website accessible | PASS |
| Receiver telemetry | Display electrical measurements | VIN, VOUT and IOUT displayed | PASS |
| Communication responsiveness | No noticeable lag | Lag resolved after firmware changes | PASS |

*Table 4-X. Base Station Communication and Web Interface Validation Results.*

The validation results demonstrated successful integration of the communication interfaces required for base station operation. UART communication allowed the transmitter ESP32 to receive information from the Power Transmission subsystem, while ESP-NOW supported wireless command transmission and receiver telemetry.

The web interface successfully displayed receiver-side electrical measurements and provided controls for voltage selection and charging operation. Firmware modifications also resolved the noticeable communication delays encountered during initial integration.

These results demonstrated the functionality of the integrated communication and monitoring architecture during bench testing.

### 4.6	Integration Takeaways

The integration of the transmitter ESP32 with the Power Transmission subsystem established a centralized communication and monitoring platform for the wireless scooter charging system.

The transition from GPIO-based communication to UART allowed additional electrical measurements and system information to be collected without requiring a redesign of the transmitter PCB. Initial communication delays were addressed through firmware modifications and changes to the serial communication setup.

The locally hosted web interface successfully combined user charging controls with electrical measurements received from the Power Transmission and Power Management subsystems. ESP-NOW communication also allowed charging commands and receiver telemetry to be exchanged between the base station and scooter unit.

This integration demonstrated the importance of managing multiple communication interfaces concurrently, maintaining firmware responsiveness, and providing accessible system diagnostics.

The completed communication architecture established the foundation for coordinating charging operations across the remaining subsystems.

## 5.  Scooter Unit Integration – ESP32 and Power Management

### 5.1 Introduction

The integration between the receiver ESP32 and the Power Management subsystem was necessary to establish control over the charging voltage, monitor electrical measurements, and implement charging protection mechanisms.

The receiver ESP32 receives charging commands from the transmitter through ESP-NOW and generates the appropriate analog voltage reference for the Power Management subsystem. Additionally, the receiver monitors input voltage, output voltage, and charging current while controlling the operation of the power converter.

The objective of this integration was to support all four charging voltage modes while ensuring reliable converter control, accurate system monitoring, and automatic shutdown during abnormal operating conditions.

### 5.2 Power Management and Electrical Interface

#### 5.2.2 Receiver ESP32 PCB and Electrical Connections

The receiver PCB was designed in Altium Designer to function as the embedded controller on the scooter side of the wireless charging system. The board utilizes an ESP32-WROOM-32E microcontroller to receive charging commands, monitor electrical measurements, control the power converter, and transmit charging status information back to the transmitter controller.

Unlike the transmitter PCB, the receiver PCB interfaces directly with the Power Management subsystem through analog and digital signals. These connections allow the receiver ESP32 to monitor input voltage, output voltage, output current, and converter status while controlling the charging voltage and converter operation.

The receiver PCB was designed to support both normal charging operation and software-based safety mechanisms, allowing the microcontroller to disable the power converter when abnormal conditions are detected.

![Receiver Schematic](Diagrams/Receiver_Schematic.png)

*Figure 5-5. Receiver PCB Schematic in Altium Designer.*

The receiver schematic shown in Figure 5-5 consists of five primary functional areas: power supply and decoupling, programming and reset circuitry, analog measurement inputs, power converter control, and hardware test points.

Power Supply and Decoupling

Unlike the transmitter PCB, the receiver PCB does not contain a dedicated voltage regulator. A regulated 3.3 V supply is provided through connector J2 by the Power Management subsystem. A 100 nF capacitor (C8) and a 10 µF capacitor (C9) provide local supply decoupling to reduce voltage fluctuations and electrical noise.

Programming and Reset Circuitry

The receiver PCB utilizes the same programming and reset architecture as the transmitter PCB. SW1 controls the GPIO0 boot signal, while SW2 controls the ESP32 enable signal. Both signals utilize 10 kΩ pull-up resistors.

Connector J3 provides access to the UART transmit, receive, and ground connections for firmware programming and serial debugging.

Analog Measurement Inputs

Three analog input signals were incorporated into the receiver PCB to monitor the electrical operation of the charging system. These signals are VIN_ADC, VOUT_ADC, and IOUT_ADC, representing the converter input voltage, output voltage, and output current, respectively.

The scaled analog signals are received from the Power Management subsystem and converted into digital measurements using the ESP32 ADC peripherals. These measurements are processed by the receiver firmware for charging monitoring, safety evaluation, and transmission to the user interface.

Power Converter Control

The receiver PCB controls the Power Management subsystem using DAC_OUT and RUN_CTRL. The DAC_OUT signal is generated using GPIO25, which supports the ESP32's internal digital-to-analog converter. This analog output adjusts the voltage reference supplied to the power converter according to the selected charging mode.

The RUN_CTRL signal is generated using GPIO27 and allows the receiver firmware to enable or disable converter operation. Additionally, the LTC_PGOOD signal is received through GPIO32 to monitor the power converter's operating status.

Hardware Test Points

Ten test points were incorporated into the receiver PCB to provide direct access to important power, programming, measurement, and control signals. These test points simplify hardware troubleshooting, calibration, and validation during subsystem integration.

| J2 Pin | Signal | ESP32 GPIO | Function |
| --- | --- | --- | --- |
| 1 | 3V3 | — | Regulated power supply |
| 2 | GND | — | Common ground |
| 3 | VIN_ADC | GPIO34 | Input voltage measurement |
| 4 | VOUT_ADC | GPIO36 | Output voltage measurement |
| 5 | IOUT_ADC | GPIO39 | Output current measurement |
| 6 | GND | — | Common ground |
| 7 | LTC_PGOOD | GPIO32 | Converter power-good status |
| 8 | RUN_CTRL | GPIO27 | Converter enable/disable |
| 9 | DAC_OUT | GPIO25 | Analog voltage control |
| 10 | NC | — | Not connected |

*Table 5-5. Receiver PCB Interface Pin Assignments.*

| Test Point | Signal | Purpose |
| --- | --- | --- |
| TP2 | 3V3 | Verify supply voltage |
| TP3 | GND | Measurement reference |
| TP4 | EN | Reset and enable testing |
| TP5 | GPIO0_BOOT | Programming mode testing |
| TP6 | VIN_ADC | Input voltage calibration |
| TP7 | VOUT_ADC | Output voltage calibration |
| TP8 | IOUT_ADC | Output current calibration |
| TP9 | LTC_PGOOD | Converter status verification |
| TP10 | RUN_CTRL | Converter shutdown verification |
| TP11 | DAC_OUT | Analog output verification |

*Table 5-6. Receiver PCB Test Point Assignments.*

![Receiver Power Management Architecture](Diagrams/Receiver_Power_Management_Architecture.png)

*Figure 5-6. Receiver ESP32 and Power Management Interface Architecture.*

![Receiver Layout](Diagrams/Receiver_Layout.png)

*Figure 5-7. Receiver PCB Layout in Altium Designer.*

PCB Layout and Routing

The receiver PCB was implemented using a two-layer design in Altium Designer. Similar to the transmitter PCB, the top copper layer was used primarily for signal routing, while the bottom copper layer provides a common ground plane.

The 10-pin interface connector (J2) was positioned along the left edge of the PCB to provide accessible connections to the Power Management subsystem. The analog measurement inputs and converter control signals were routed between this connector and the corresponding ESP32 pins.

The test points for VIN_ADC, VOUT_ADC, IOUT_ADC, LTC_PGOOD, RUN_CTRL, and DAC_OUT were positioned near their associated signal routes. This arrangement allows individual signals to be measured during subsystem integration, calibration, and fault testing.

The power supply decoupling capacitors were positioned near the ESP32 power connections to improve supply stability. The ESP32 module was positioned along the right edge of the PCB, allowing its antenna to extend beyond the board outline and reducing interference from surrounding copper.

The UART programming header and boot and reset buttons maintain a similar arrangement to the transmitter PCB, providing consistency between the two hardware designs and simplifying firmware programming and troubleshooting.

| Design Feature | Transmitter PCB | Receiver PCB |
| --- | --- | --- |
| Microcontroller | ESP32-WROOM-32E | ESP32-WROOM-32E |
| Input supply | 5 V | 3.3 V |
| Onboard voltage regulator | TLV62569 | Not required |
| Subsystem connector | 5-pin | 10-pin |
| Primary function | User control and communication | Monitoring and converter control |
| Analog measurement inputs | None shown | Three |
| Test points | 7 | 10 |
| PCB layers | 2 | 2 |

*Table 5-7. Comparison of Transmitter and Receiver PCB Designs.*

![Receiver 3D](Diagrams/Receiver_3D.png)

*Figure 5-8. Three-Dimensional Model of the Receiver PCB.*

The three-dimensional rendering shown in Figure 5-8 provides a physical representation of the receiver PCB before fabrication and assembly. The rendering was used to visually inspect component footprints, solder pads, connector placement, test point accessibility, and overall board geometry.

The receiver PCB maintains a similar physical arrangement to the transmitter PCB while incorporating additional connections required for integration with the Power Management subsystem. The placement of the measurement and control signal test points allows convenient access during sensor calibration and converter testing.

### 5.3 DAC Voltage Control and Converter Operation

The receiver ESP32 was integrated with the Power Management subsystem to provide adjustable charging voltage control, electrical monitoring, and converter enable and disable functionality.

The initial GPIO-based voltage selection approach developed during ECEN 403 was replaced with an analog voltage control method utilizing the ESP32's internal digital-to-analog converter (DAC). This approach allows the receiver microcontroller to adjust the output voltage of the LTC3779-based power converter according to the voltage mode selected by the user.

The integration required coordination between the embedded control firmware and the Power Management circuitry to establish appropriate DAC output values, converter control logic, and electrical feedback signals.

The Power Management hardware was developed by Neil Karraker, while Jesse Chukwu developed the embedded controller hardware and firmware. Integration connected the converter’s sensing and control circuits to the ESP32 so that user commands could produce the required electrical response. The Power Management design and bench measurements provided the signal relationships needed to configure voltage selection, measurement scaling, and converter enable logic.

The Power Management PCB uses an LTC3779-based buck-boost converter to regulate the charging output. Its interface provides input-voltage, output-voltage, and output-current measurements to the ESP32, while receiving DAC_OUT and RUN_CTRL signals from the controller. The boards share a common ground so that the analog measurements and control voltages use the same reference. The Power Management PCB also includes an AP63203 regulator to provide the nominal 3.3 V supply for the controller interface.

The DAC-controlled feedback approach was included in the ECEN 403 Power Management design. During ECEN 404, this interface was connected to the ESP32 and evaluated using the controller’s actual DAC output. This connected the Power Management voltage-setting circuit to the user-selected charging modes implemented in the embedded firmware.

#### 5.3.1 DAC Voltage Control

The DAC_OUT signal is generated through GPIO25 of the receiver ESP32 and supplied to the feedback circuitry of the Power Management subsystem. The ESP32 utilizes an 8-bit DAC, allowing digital values ranging from 0 to 255 to be converted into analog output voltages.

The power converter utilizes an inverse relationship between the DAC control voltage and its regulated output voltage. A higher DAC voltage corresponds to a lower converter output voltage, while a lower DAC voltage corresponds to a higher converter output voltage.

On the Power Management PCB, the DAC signal changes the converter’s feedback setting. The LTC3779 circuitry performs voltage and current regulation, while the ESP32 selects the voltage setting and supervises converter operation. Selecting a different battery mode changes the voltage setting; it does not independently program a different hardware current limit.

The nominal battery modes of 36 V, 48 V, 52 V, and 60 V correspond to target charging voltages of 42.0 V, 54.6 V, 58.8 V, and 67.2 V, respectively. Establishing the relationship between the ESP32 DAC output and converter output was therefore necessary to translate the user’s selection into the appropriate charging-voltage setting.

Experimental calibration was performed to determine the appropriate DAC values for each supported charging mode. A digital multimeter was used to measure the analog output voltage and establish the relationship between the programmed DAC values and the physical output.

![Report Figure 2110](Diagrams/Report_Figure_2110.png)

![Report Figure 2112](Diagrams/Report_Figure_2112.png)

The theoretical DAC voltage step is approximately 12.94 mV. However, the actual DAC output differs from the ideal mathematical relationship due to hardware limitations, supply voltage variation, and DAC nonlinearity. Experimental measurements were therefore used to establish the appropriate digital values for each charging mode.

| Nominal Battery Voltage | DAC Digital Value | Measured DAC Output |
| --- | --- | --- |
| 36 V | 255 | 3.000 V |
| 48 V | 137 | 1.638 V |
| 52 V | 93 | 1.152 V |
| 60 V | 8 | 0.160 V |

*Table 5-13. Experimental DAC Voltage Calibration Results.*

The experimental DAC measurements shown in Table 5-13 were used to establish the voltage control settings for the receiver firmware. Each nominal battery voltage was assigned a calibrated DAC value, allowing the receiver ESP32 to configure the Power Management subsystem according to the user's selection.

#### 5.3.2 Converter Enable and Disable Control

In addition to controlling the charging voltage, the receiver ESP32 manages the operation of the power converter through the RUN_CTRL signal connected to GPIO27.

The implemented control interface utilizes inverted logic, where a HIGH output disables the power converter and a LOW output permits converter operation.

This inverted behavior is produced by transistor Q5, an MMBT2222A on the Power Management PCB. RUN_CTRL connects to its base through a 1 kΩ resistor, its emitter connects to ground, and its collector connects to the LTC_RUN node. A 10 kΩ resistor connects VIN to the collector and LTC_RUN node. When GPIO27 is HIGH, Q5 conducts and pulls LTC_RUN low, disabling the converter. When GPIO27 is LOW, Q5 turns off and the pull-up resistor permits LTC_RUN to rise, enabling the converter.

RUN_CTRL and LTC_RUN are therefore separate electrical nodes. The ESP32 provides the low-voltage control signal at RUN_CTRL, while Q5 controls the converter’s RUN input. This distinction was necessary when coordinating the hardware interface with the firmware’s enable and shutdown commands.

When the user issues a START command, the receiver firmware evaluates the system's operating conditions before allowing the converter to operate. When a STOP command or fault condition occurs, the receiver firmware drives RUN_CTRL HIGH to disable the converter.

This implementation provides a software-controlled shutdown mechanism that supports normal charging control and emergency fault response.

| Operating Condition | GPIO27 State | Expected Signal Voltage | Converter State |
| --- | --- | --- | --- |
| OFF | HIGH | ≈ 3.3 V | Disabled |
| Valid START | LOW | ≈ 0 V | Enabled |
| STOP | HIGH | ≈ 3.3 V | Disabled |
| Fault detected | HIGH | ≈ 3.3 V | Disabled |

*Table 5-14. RUN_CTRL Converter Control Logic.*

#### 5.3.3 Integrated Converter Output Testing

Following DAC calibration, the receiver ESP32 was connected to the Power Management subsystem to evaluate the relationship between the generated analog control voltage and the actual converter output.

Each supported nominal battery voltage was selected, and the corresponding converter output voltage was measured using a digital multimeter. The measured values were compared against the target charging voltages to evaluate the accuracy of the integrated voltage control system.

For these measurements, the Power Management PCB was powered by a BK Precision High Current DC Regulated Power Supply at an input voltage of 24 V. The connected load was a Keysight EL34243A DC Electronic Load.

| Battery Mode | DAC Output | Target Charging Voltage | Measured Converter Output | Absolute Error |
| --- | --- | --- | --- | --- |
| 36 V | 3.000 V | 42.0 V | 41.4157 V | 1.39% |
| 48 V | 1.638 V | 54.6 V | 53.436 V | 2.13% |
| 52 V | 1.152 V | 58.8 V | 57.668 V | 1.93% |
| 60 V | 0.160 V | 67.2 V | 66.335 V | 1.29% |

*Table 5-15. Integrated Power Converter Output Voltage Results.*

![Report Figure 2139](Diagrams/Report_Figure_2139.png)

*Figure 5-12. Target and Measured Power Converter Output Voltages.*

The integrated voltage control tests demonstrated that the receiver ESP32 successfully adjusted the Power Management converter output across all four supported charging modes.

The maximum absolute voltage error was approximately 2.13%, occurring during the 48 V battery mode test. The average absolute voltage error across all four charging modes was approximately 1.68%.

These results demonstrate the effectiveness of the calibrated DAC control method and support the implementation of the User Voltage Controller requirement defined in Section 3.2.1.2 of the Functional System Requirements document.

### 5.4 Voltage and Current Calibration

The receiver ESP32 was responsible for monitoring the electrical operating conditions of the Power Management subsystem. Three analog input signals were provided by the power management circuitry to represent the converter input voltage, output voltage, and output current.

Because the actual converter voltages exceed the permissible input voltage of the ESP32, scaled analog signals were supplied to the microcontroller. The receiver firmware converts these signals into digital measurements and applies mathematical scaling factors to reconstruct the corresponding electrical values.

Experimental calibration was performed to improve measurement accuracy by comparing the calculated firmware values against measurements obtained using a digital multimeter. The resulting measurements were transmitted to the transmitter ESP32 through ESP-NOW and displayed on the web interface.

| Signal | ESP32 Pin | Test Point | Measurement |
| --- | --- | --- | --- |
| VIN_ADC | GPIO34 | TP6 | Converter input voltage |
| VOUT_ADC | GPIO36 | TP7 | Converter output voltage |
| IOUT_ADC | GPIO39 | TP8 | Converter output current |

*Table 5-18. Receiver ADC Measurement Signal Assignments.*

#### 5.4.1 Analog-to-Digital Conversion

The ESP32 utilizes a 12-bit analog-to-digital converter, producing digital values ranging from 0 to 4095. During initial development, the digital ADC readings were converted into approximate analog voltages using the nominal 3.3 V reference voltage.

![Report Figure 2152](Diagrams/Report_Figure_2152.png)

The idealized ADC conversion provides a nominal voltage resolution of approximately 0.806 mV. However, variations in the ESP32 ADC characteristics introduced measurement inaccuracies. To improve accuracy, the receiver firmware was subsequently modified to utilize the calibrated analogReadMilliVolts() function instead of relying solely on the nominal ADC conversion equation.

#### 5.4.2 Input Voltage Calibration (VIN)

The input voltage measurement is acquired through GPIO34. The Power Management subsystem uses a voltage divider to reduce the converter input voltage to a level suitable for measurement by the ESP32.

A scaling factor of 9.1818 was implemented in the receiver firmware to reconstruct the actual converter input voltage from the measured ADC voltage.

The Power Management input-voltage divider uses a 180 kΩ upper resistor and a 22 kΩ lower resistor connected to ground. Its nominal scaling factor is therefore:

This circuit reduces the converter input voltage to a smaller signal that can be measured by GPIO34. The firmware reconstructs the input voltage using this hardware relationship.

![Report Figure 2160](Diagrams/Report_Figure_2160.png)

![Report Figure 2162](Diagrams/Report_Figure_2162.png)

| Converter Input | Calculated ADC Voltage | Condition |
| --- | --- | --- |
| 19 V | 2.069 V | Lower operating limit |
| 24 V | 2.614 V | Nominal operation |
| 27 V | 2.941 V | Upper operating limit |

*Table 5-19. Input Voltage ADC Scaling and Operating Limits.*

The reconstructed input voltage is used by the receiver firmware to determine whether the converter is operating within its acceptable input voltage range. Measurements below 19 V or above 27 V trigger the corresponding protection mechanism and disable converter operation.

#### 5.4.3 Output Voltage Calibration (VOUT)

The output voltage measurement is acquired through GPIO36. Similar to the input voltage measurement, the Power Management subsystem provides a scaled analog voltage that represents the actual converter output.

The output-voltage divider on the Power Management PCB uses a 220 kΩ upper resistor and a 10 kΩ lower resistor. The nominal relationship between the converter output and the ADC signal is

During initial integration testing, differences were observed between the voltage displayed on the web interface and the voltage measured using a digital multimeter. These differences became more significant at higher charging voltage selections.

To address this issue, the voltage scaling factor and ADC conversion method were investigated and adjusted during firmware development.

![Report Figure 2174](Diagrams/Report_Figure_2174.png)

| Battery Mode | Website Reading | Multimeter Reading | Approx. Error |
| --- | --- | --- | --- |
| 36 V | 41 V | 41 V | 0% |
| 48 V | 54 V | 53 V | 1.89% |
| 52 V | 58 V | 57 V | 1.75% |
| 60 V | 70 V | 66 V | 6.06% |

*Table 5-20. Preliminary Output Voltage Measurement Comparison.*

The preliminary measurements indicated that the output voltage measurement error increased at higher voltage selections. The largest observed discrepancy occurred during the 60 V battery mode test. These results demonstrated the need for additional ADC calibration to improve the accuracy of the voltage measurements displayed on the user interface.

#### 5.4.4 Output Current Calibration (IOUT)

The output current measurement is acquired through GPIO39. Unlike the voltage measurements, the current sensing circuit produces an analog voltage proportional to the measured current with an additional zero-current offset.

During integration with the Power Management subsystem, the current calculation was updated to incorporate a zero-current offset of 0.149 V and a sensor sensitivity of 0.500 V/A.

The Power Management current-sensing circuit uses an INA240A1 amplifier to measure the voltage across the 25 mΩ shunt resistor R5. The amplifier’s nominal gain of 20 V/V gives a current-sensing sensitivity of:

The reference connections of the current sensor produce an output offset, so a small positive sensor voltage can be present even when the load is not drawing charging current. This offset must be accounted for when converting the sensor voltage into current. Characterizing the hardware response was particularly relevant to integration because the firmware uses the current measurement to identify the low-current condition associated with charging completion.

Subtracting the zero-current offset from the measured ADC voltage allows the firmware to calculate the actual output current.

![Report Figure 2187](Diagrams/Report_Figure_2187.png)

| Output Current | Calculated ADC Voltage |
| --- | --- |
| 0.00 A | 0.149 V |
| 0.05 A | 0.174 V |
| 0.10 A | 0.199 V |
| 0.25 A | 0.274 V |
| 0.50 A | 0.399 V |
| 1.00 A | 0.649 V |
| 1.75 A | 1.024 V |

*Table 5-21. Calculated Output Current Sensor Voltage Relationship.*

![Report Figure 2190](Diagrams/Report_Figure_2190.png)

*Figure 5-14. Calculated Output Current Sensor Characteristics.*

Measured Current-Sensor Response

The current-sensing hardware was characterized by changing the commanded electronic-load current and recording the INA240 output voltage. These measurements provided a comparison with the sensor relationship used during firmware development.

| Commanded load Current (A) | Measured INA240 output (V) |
| --- | --- |
| 0 | 0.152 |
| 0.5 | 0.407 |
| 0.75 | 0.534 |
| 1 | 0.661 |
| 1.2 | 0.763 |
| 1.4 | 0.864 |
| 1.6 | 0.965 |
| 1.7 | 1.016 |

*Figure 5-23. Measured INA240 Response to Commanded Electronic-Load Current.*

The measured output increased approximately linearly over the tested range. At zero commanded load current, the recorded sensor output was 0.152 V. At a commanded current of 1.70 A, the output increased to 1.016 V. These results supported the use of the sensing circuit as an analog input to the ESP32.

#### 5.4.5 Calibration Improvements and Results

The receiver firmware was updated to utilize calibrated ADC voltage readings and multiple-sample averaging to reduce fluctuations in the electrical measurements. Sixteen ADC samples were averaged to improve measurement stability in the updated firmware.

The calibrated input voltage and current measurements also provide the foundation for the receiver's protection mechanisms. For example, an output current of 0.10 A corresponds to an ADC voltage of approximately 0.199 V, which can be used as part of the charging completion detection logic.

The integration of voltage and current measurement capabilities allowed the embedded controller to monitor the operating conditions of the Power Management subsystem and provide electrical telemetry to the user interface.

### 5.5 Safety and Failsafe Integration

Several software-based protection mechanisms were incorporated into the receiver ESP32 firmware to improve system reliability and prevent unsafe charging conditions.

The receiver continuously monitors electrical measurements, communication status, and charging conditions. When an abnormal condition is detected, the firmware can disable the Power Management converter by driving the RUN_CTRL signal HIGH.

The primary protection mechanisms developed during ECEN 404 include communication loss detection, input undervoltage protection, input overvoltage protection, low-current charging completion detection, and fault recovery logic.

These mechanisms were developed to address the Built-In Test (BIT), Failure Detection, Isolation and Recovery (FDIR), and failsafe requirements defined in Section 3.2.5 of the Functional System Requirements document.

| Protection Mechanism | Trigger Condition | Firmware Response | Purpose |
| --- | --- | --- | --- |
| Communication loss | No valid packet for 3 seconds | Disable converter | Prevent uncontrolled charging |
| Undervoltage | VIN below 19 V | Disable converter | Protect against insufficient input voltage |
| Overvoltage | VIN above 27 V | Disable converter | Protect against excessive input voltage |
| Low-current cutoff | IOUT below 0.1 A and completion conditions satisfied | Terminate charging | Detect charging completion |
| Fault recovery | Recovery conditions not satisfied | Reject START command | Prevent unintended restart |

*Table 5-25. Embedded Safety and Protection Mechanisms.*

#### 5.5.1 Communication Loss Protection

Reliable communication between the transmitter and receiver ESP32 microcontrollers is necessary to maintain user control of the charging system. A communication timeout mechanism was implemented to prevent the converter from continuing operation if the wireless connection is interrupted.

The receiver firmware maintains a timestamp representing the most recently received valid ESP-NOW packet. If the elapsed time reaches the configured timeout of 3000 milliseconds, the receiver detects a communication loss fault.

Upon detecting this condition, the receiver drives GPIO27 HIGH, disabling the Power Management converter. The communication fault remains latched to prevent charging from automatically resuming when communication is restored.

To resume operation following a communication loss fault, the wireless connection must first be restored. The user must then issue a STOP command followed by a new START command. This recovery sequence requires intentional user intervention before charging can resume.

![Report Figure 2214](Diagrams/Report_Figure_2214.png)

*Figure 5-19. Communication Loss Detection and Fault Recovery Flowchart.*

Communication Loss Testing

Communication loss testing was performed by interrupting the wireless connection between the transmitter and receiver ESP32 microcontrollers. The receiver firmware was evaluated for its ability to detect the communication timeout, disable the converter, and prevent unintended restart.

The fault recovery sequence was also evaluated to verify that restoring wireless communication alone would not automatically resume charging. This protection mechanism supports the critical fault detection and failsafe requirements defined in Sections 3.2.5.1.1.1 and 3.2.5.1.2 of the Functional System Requirements document.

#### 5.5.2 Input Voltage Protection

The Power Management subsystem requires an acceptable input voltage to operate properly. To protect the power converter from abnormal input conditions, undervoltage and overvoltage detection mechanisms were incorporated into the receiver ESP32 firmware.

The acceptable input voltage range was established as 19 V to 27 V, with a nominal operating voltage of 24 V. The receiver continuously monitors the VIN_ADC signal through GPIO34 and converts the measured analog voltage into the corresponding converter input voltage.

If the reconstructed input voltage falls below 19 V or exceeds 27 V, the receiver firmware drives RUN_CTRL HIGH, disabling the power converter. This prevents the converter from continuing operation outside the established input voltage range.

The protection function combines the input-voltage sensing circuit with the converter enable interface. VIN_ADC provides the measurement used to detect an abnormal input condition, and RUN_CTRL provides the shutdown command. When an abnormal input condition is detected, the ESP32 drives RUN_CTRL HIGH, turning Q5 on. Q5 then pulls LTC_RUN LOW, disabling the LTC3779 converter.

| Input Voltage | Operating Condition | RUN_CTRL Response | Converter Operation |
| --- | --- | --- | --- |
| Below 19 V | Undervoltage | HIGH | Disabled |
| 19–27 V | Acceptable voltage | Depends on charging command and other safety checks | Operation permitted |
| Above 27 V | Overvoltage | HIGH | Disabled |

*Table 5-26. Input Voltage Protection Thresholds and Converter Response.*

![Report Figure 2227](Diagrams/Report_Figure_2227.png)

*Figure 5-20. Input Undervoltage and Overvoltage Protection Logic.*

Input Voltage Protection Testing

To evaluate the input voltage protection mechanisms, the VIN_ADC interface was used to represent different converter input voltage conditions. This approach allows the receiver firmware's protection logic to be evaluated using scaled analog voltages rather than directly applying abnormal voltages to the power converter.

The receiver firmware evaluates the reconstructed input voltage and determines whether converter operation should be permitted. The RUN_CTRL signal provides a measurable indication of the firmware's shutdown response.

Testing these conditions provides a method of validating the embedded controller's ability to detect abnormal input voltages and prevent converter operation outside the established operating range.

| Simulated VIN | Calculated ADC Input | Expected Condition | Expected RUN_CTRL | Expected Response |
| --- | --- | --- | --- | --- |
| 18 V | 1.960 V | Undervoltage | HIGH | Shutdown |
| 19 V | 2.069 V | Lower limit | Command dependent | Operation permitted |
| 24 V | 2.614 V | Normal | Command dependent | Operation permitted |
| 27 V | 2.941 V | Upper limit | Command dependent | Operation permitted |
| 28 V | 3.050 V | Overvoltage | HIGH | Shutdown |

*Table 5-27. Input Voltage Protection Test Conditions.*

The input voltage protection mechanism provides an additional layer of safety between the Power Reception and Power Management subsystems. By continuously evaluating the converter input voltage, the receiver ESP32 can detect abnormal electrical conditions and initiate a software-controlled shutdown.

This implementation supports the critical fault detection and failsafe requirements defined in Sections 3.2.5.1.1.1 and 3.2.5.1.2 of the Functional System Requirements document.

#### 5.5.3 Low-Current Charging Completion Detection

A low-current cutoff mechanism was developed to allow the receiver ESP32 to terminate charging when the output current decreases below a defined threshold near the end of the charging cycle.

During constant-current and constant-voltage charging, the charging current typically decreases as the battery approaches its target charging voltage. The receiver firmware uses output voltage and current measurements to identify this condition.

An output current threshold of 0.10 A was established for charging completion detection. However, low output current alone is not sufficient to determine that a battery has completed charging. Additional qualification conditions were incorporated to prevent premature shutdown during startup or temporary current fluctuations.

Low-Current Threshold Calculation

Using the current sensor calibration equation established in Section 5.3.4, the ADC voltage corresponding to the low-current cutoff threshold was calculated. The current sensor has a zero-current offset of 0.149 V and a sensitivity of 0.500 V/A.

![Report Figure 2244](Diagrams/Report_Figure_2244.png)

The calculated ADC voltage corresponding to the 0.10 A cutoff threshold is approximately 0.199 V. This value provides a reference for evaluating the charging current and determining when the low-current condition has been reached.

Charging Completion Qualification

Additional timing and voltage conditions were introduced into the charging completion logic to distinguish normal current tapering from temporary low-current conditions.

The developed test firmware first checks that charging current has been established. It then evaluates whether the converter output voltage remains within a specified voltage window. Once these conditions are satisfied, the firmware monitors the output current to determine whether it remains below the cutoff threshold for a specified duration.

When all charging completion conditions are satisfied, the firmware drives RUN_CTRL HIGH to disable the power converter.

The converter hardware and ESP32 have separate roles in this process. The LTC3779 circuitry regulates the charging output, while the ESP32 monitors the voltage and current signals and determines when the termination conditions are satisfied. The current-sensor response and output-voltage scaling therefore directly affect the controller’s interpretation of charging progress.

| Qualification Condition | Configured Value | Purpose |
| --- | --- | --- |
| Charging current established | At least 0.20 A for 3 seconds | Prevent premature cutoff |
| Output voltage qualification | Within target voltage window for 10 seconds | Identify constant-voltage operation |
| Low-current threshold | Below 0.10 A | Identify current tapering |
| Low-current duration | 30 seconds | Prevent shutdown from temporary fluctuations |

*Table 5-28. Developed Charging Completion Qualification Parameters.*

![Report Figure 2253](Diagrams/Report_Figure_2253.png)

*Figure 5-21. Developed Low-Current Charging Completion Logic.*

Testing Challenges and Firmware Improvements

During testing of the 36 V battery mode, difficulties were encountered with the output voltage qualification condition. The original voltage qualification window ranged from 41.116 V to 41.716 V.

Small variations in the converter output voltage could cause the measurement to fall outside this window, preventing the charging completion logic from satisfying its required qualification conditions. As a result, a low-current condition could be detected without initiating converter shutdown.

To address this limitation, a revised firmware configuration was developed with a wider voltage tolerance for charging completion detection. The tolerance was increased from ±0.30 V to ±0.60 V for the 36 V charging mode while maintaining the separate startup qualification settings.

This modification was intended to improve charging completion detection without removing the voltage qualification requirement.

| Parameter | Original Configuration | Revised Configuration |
| --- | --- | --- |
| Voltage tolerance | ±0.30 V | ±0.60 V |
| Lower voltage limit | 41.116 V | 40.816 V |
| Upper voltage limit | 41.716 V | 42.016 V |

*Table 5-29. Charging Completion Voltage Qualification Adjustment.*

Charging Completion Testing

An electronic load was used to represent different charging current conditions during bench testing. The developed test procedure involved establishing a normal charging current and subsequently reducing the load current to simulate the current tapering associated with charging completion.

The receiver firmware was evaluated for its ability to recognize the low-current condition and initiate converter shutdown when the required qualification conditions were satisfied.

| Test Stage | Current | Duration | Test Result |
| --- | --- | --- | --- |
| Establish charging | 0.50 A | 15 seconds | PASS |
| Simulate current tapering | Approximately 0.05 A | At least 30 seconds | PASS |
| Completion qualification | Below 0.10 A | Qualification satisfied | PASS |
| Converter shutdown | Approximately 0 A | After cutoff | PASS |

*Table 5-30. Low-Current Cutoff Bench Test Results.*

#### 5.5.4 BIT Fault Logging and Notifications

A Built-In Test (BIT) mechanism was developed within the receiver ESP32 firmware to monitor system operating conditions and identify abnormal behavior during charging.

The BIT mechanism evaluates communication status, input voltage, output voltage, and output current measurements to support fault detection and charging protection.

When a critical fault is detected, the receiver firmware initiates the appropriate protective response and generates diagnostic information. This information assists with identifying the cause of the shutdown and troubleshooting the system.

Fault reporting was also incorporated into the communication architecture to allow system status information to be transmitted to the transmitter ESP32 and presented through the web interface.

Fault Detection and Diagnostic Messages

Diagnostic messages were incorporated into the receiver firmware to assist with testing and troubleshooting. When communication loss or abnormal input voltage conditions are detected, the firmware identifies the operating condition and initiates the corresponding converter shutdown response.

The Arduino IDE serial monitor was used during development to observe diagnostic information, including received commands, electrical measurements, communication failures, and charging conditions.

For communication loss faults, the firmware also prevents the user from restarting charging until communication has been restored and the required recovery sequence has been completed.

| Detected Condition | Trigger | System Response | Reported Condition |
| --- | --- | --- | --- |
| Communication loss | No valid packet for 3000 ms | Disable converter | Communication fault |
| Undervoltage | VIN below 19 V | Disable converter | Input undervoltage |
| Overvoltage | VIN above 27 V | Disable converter | Input overvoltage |
| Low output current | IOUT below 0.10 A | Evaluate completion conditions | Low current |
| Charging completion | Completion conditions satisfied | Disable converter | Charging terminated |
| Invalid restart | Recovery conditions not satisfied | Reject START | START rejected |

*Table 5-31. BIT Diagnostic Conditions and System Responses.*

The following diagnostic messages demonstrate the communication loss and restart protection logic developed in the receiver firmware.

===== COMMUNICATION LOSS FAULT =====

No valid transmitter packet for 3000 ms

RUN_CTRL HIGH

Reconnect, press STOP, then START.

START REJECTED: restore link and press STOP first.

*Figure 5-22. Example Communication Loss and Restart Diagnostic Messages.*

False Alarm Prevention

To reduce unnecessary charging interruptions, timing and qualification conditions were incorporated into the protection logic.

The communication loss mechanism utilizes a three-second timeout rather than disabling the converter immediately following a missed packet. Similarly, the developed low-current cutoff mechanism requires additional voltage and timing conditions before identifying charging completion.

These design decisions were intended to prevent temporary fluctuations in measurements or wireless communication from causing unnecessary shutdowns.

To reduce unnecessary charging interruptions, timing and qualification conditions were incorporated into the protection logic.

The communication loss mechanism utilizes a three-second timeout rather than disabling the converter immediately following a missed packet. Similarly, the developed low-current cutoff mechanism requires additional voltage and timing conditions before identifying charging completion.

These design decisions were intended to prevent temporary fluctuations in measurements or wireless communication from causing unnecessary shutdowns.

Web Interface Fault Notifications

System status reporting was incorporated into the communication between the receiver and transmitter ESP32 microcontrollers. This allows operating conditions and fault information to be presented through the web interface.

Providing fault information through the dashboard reduces the user's dependence on direct access to the Arduino IDE serial monitor and improves the accessibility of system diagnostics.

The diagnostic architecture supports the critical fault detection, false alarm prevention, and failsafe requirements defined in the Functional System Requirements document. Serial diagnostic messages provide troubleshooting information, although permanent local storage of fault history was not independently verified.

| FSR Requirement | Requirement Description | Implementation |
| --- | --- | --- |
| 3.2.5.1.1.1 | BIT Critical Fault Detection | Communication loss and abnormal input voltage detection |
| 3.2.5.1.1.2 | BIT False Alarms | Communication timeout and charging qualification logic |
| 3.2.5.1.1.3 | BIT Log | Serial diagnostic reporting; stored history not verified |
| 3.2.5.1.2 | Failsafe | Converter shutdown and controlled fault recovery |

*Table 5-32. BIT and Failsafe Requirement Traceability.*

### 5.6 Integrated Testing and Verification

Integration testing was conducted throughout ECEN 404 to evaluate the functionality of the Embedded Control and Communication subsystem when connected to the other subsystems of the wireless scooter charger.

Unlike the initial ECEN 403 prototype, ECEN 404 validation involved custom ESP32 PCBs, actual converter control signals, electrical measurements, wireless communication, and embedded safety mechanisms.

Testing was performed incrementally, beginning with individual PCB verification and progressing toward communication testing, Power Management integration, Power Transmission integration, web interface functionality, and fault detection.

The following sections summarize the recorded measurements, integration results, and validation status of the implemented functionality.

#### 5.6.1 Hardware and Communication Validation

Hardware validation focused on confirming that both custom ESP32 PCBs could be programmed and perform their intended communication and control functions.

The transmitter and receiver controllers were evaluated through wireless command transmission, voltage mode selection, charging control, and telemetry exchange. Communication with the Power Transmission subsystem was also evaluated through the UART interface.

The results demonstrated the transition from independent ESP32 development boards to custom embedded controllers capable of interfacing with the other charging subsystems.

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

*Table 5-33. Hardware and Communication Integration Validation Results.*

#### 5.6.2 Power Management Integration Validation

Integration with the Power Management subsystem was evaluated by selecting each supported battery voltage through the user interface and measuring the corresponding DAC control voltage and converter output voltage.

The receiver ESP32 successfully generated different analog reference voltages corresponding to the four supported charging modes. The resulting converter output voltages demonstrated the ability of the embedded controller to configure the Power Management subsystem according to the selected battery voltage.

| Battery Mode | Measured DAC | Target Output | Measured Output | Error |
| --- | --- | --- | --- | --- |
| 36 V | 3.000 V | 42.0 V | 41.4157 V | 1.39% |
| 48 V | 1.638 V | 54.6 V | 53.436 V | 2.13% |
| 52 V | 1.152 V | 58.8 V | 57.668 V | 1.93% |
| 60 V | 0.160 V | 67.2 V | 66.335 V | 1.29% |

*Table 5-34. Power Management Integration Measurement Summary.*

The converter responded to all four voltage selections. Relative to the target voltages listed in Table 5-34, the average absolute percentage error was approximately 1.68%, with a maximum error of 2.13%.

These results demonstrate the functionality of the DAC-based voltage control interface between the receiver ESP32 and the Power Management subsystem.

#### 5.6.3 Safety and Failsafe Validation

Safety validation focused on evaluating the embedded controller's ability to identify abnormal operating conditions and disable converter operation when necessary.

The developed protection mechanisms included communication loss detection, input voltage protection, low-current charging completion detection, diagnostic reporting, and controlled fault recovery.

| Validation Test | Success Criteria | Implementation | Status |
| --- | --- | --- | --- |
| Communication loss | Disable converter after timeout | 3000 ms timeout | Implemented |
| Undervoltage | Disable below 19 V | VIN protection logic | Implemented |
| Overvoltage | Disable above 27 V | VIN protection logic | Implemented |
| Low-current cutoff | Terminate charging when qualified | 0.10 A threshold | PASS |
| Fault recovery | Prevent automatic restart | STOP followed by START | Implemented |
| BIT reporting | Generate fault information | Serial diagnostics | Implemented |
| Manual shutdown | Disable converter after STOP | RUN_CTRL HIGH | PASS |

*Table 5-35. Safety and Failsafe Validation Summary.*

#### 5.6.4 Functional System Requirements Validation

The integration results were evaluated against the applicable Functional System Requirements to determine how the implemented embedded controller addressed the required charging control, monitoring, and protection functions.

| FSR Number | Requirement | Validation Evidence | Status |
| --- | --- | --- | --- |
| 3.2.1.1 | Universal Voltage Regulation | Four measured converter outputs | Demonstrated |
| 3.2.1.2 | User Voltage Controller | Voltage mode selection and DAC control | Demonstrated |
| 3.2.1.3 | App Charge Monitor | Dashboard and receiver telemetry | Demonstrated |
| 3.2.5.1.1.1 | BIT Critical Fault Detection | Fault detection firmware | Implemented |
| 3.2.5.1.1.2 | BIT False Alarms | Timeout and qualification conditions | Implemented |
| 3.2.5.1.1.3 | BIT Log | Serial diagnostic reporting | Partially demonstrated |
| 3.2.5.1.2 | Failsafe | RUN_CTRL shutdown and restart logic | Implemented |

*Table 5-36. Embedded Control and Communication FSR Validation Summary.*

The integration results demonstrate that the Embedded Control and Communication subsystem provides the necessary interfaces for user interaction, wireless communication, converter voltage control, and electrical monitoring.

The developed safety mechanisms provide additional protection during abnormal operating conditions. Together, these functions allow the embedded controllers to coordinate operation between the user interface, Power Transmission subsystem, and Power Management subsystem.

### 5.7 Integration Takeaways

The integration between the receiver ESP32 and the Power Management subsystem successfully demonstrated user-controlled voltage regulation, electrical monitoring, and converter control using a custom embedded controller.

The calibrated DAC output allowed the power converter to respond to all four supported battery voltage selections, achieving an average absolute voltage error of approximately 1.68%. The ADC interfaces also enabled voltage and current measurements to be transmitted to the web interface through ESP-NOW communication.

Software-based protection mechanisms were developed to address communication loss, abnormal input voltage, and charging completion. The RUN_CTRL interface provided a method of disabling the power converter during abnormal operating conditions.

The integration process demonstrated the importance of hardware troubleshooting, sensor calibration, communication reliability, and coordination between embedded firmware and power electronics.

Future improvements include further measurement calibration, permanent fault history storage, and extended testing under actual battery charging conditions.

### 8.3 Communication Results

The integrated communication system was tested to verify that the transmitter and receiver ESP32s could exchange charging commands and electrical measurements while communicating with their respective power electronics subsystems.

The transmitter ESP32 manages user interaction and communication with the Power Transmission subsystem, while the receiver ESP32 controls and monitors the Power Management subsystem. Together, these controllers provide bidirectional communication between the charging dock and scooter unit.

| Function | Transmitter ESP32 | Receiver ESP32 |
| --- | --- | --- |
| Web server hosting | Yes | No |
| User voltage selection | Processes selection | Executes selection |
| ESP-NOW communication | Yes | Yes |
| START and STOP commands | Transmits commands | Processes commands |
| ADC measurements | — | Yes |
| DAC voltage control | No | Yes |
| Converter enable/disable | Sends request | Controls RUN_CTRL |
| System fault monitoring | Displays status | Evaluates receiver faults |

#### 8.3.1 ESP-NOW Communication

ESP-NOW was utilized to establish direct wireless communication between the two ESP32 microcontrollers without requiring an external Wi-Fi network or internet connection.

The transmitter sends voltage selections and charging commands to the receiver. The receiver processes these commands and returns electrical measurements, charging status, and system information to the transmitter for display on the website.

Periodic packet transmission maintains communication between the controllers and supports communication loss detection.

![ESP NOW Architecture](Diagrams/ESP_NOW_Architecture.png)

*Figure 8-5. Bidirectional ESP-NOW Communication Architecture.*

| Data | Direction | Purpose |
| --- | --- | --- |
| Voltage mode | TX → RX | Select battery voltage profile |
| START | TX → RX | Request charging |
| STOP | TX → RX | Terminate charging |
| NONE | TX → RX | No new charging command |
| Input voltage | RX → TX | Monitor converter input |
| Output voltage | RX → TX | Monitor charging voltage |
| Output current | RX → TX | Monitor charging current |
| Charging status | RX → TX | Report charging activity |
| System status | RX → TX | Report receiver operating conditions |

*Table 8-2. Wireless Communication Data Exchange.*

#### 8.3.2 ESP-NOW Communication Testing

Communication testing was performed by transmitting each of the four supported voltage selections from the transmitter ESP32 to the receiver ESP32. The Arduino IDE serial monitor was used to verify that the receiver correctly interpreted the transmitted voltage selections and START and STOP commands.

Both ESP32 modules were configured using their respective MAC addresses to establish direct peer-to-peer communication.

| Device | MAC Address | Function |
| --- | --- | --- |
| Transmitter ESP32 | E0:8C:FE:6E:FB:30 | Command transmission and status reception |
| Receiver ESP32 | E0:8C:FE:78:9F:D8 | Command reception and telemetry transmission |

*Table 8-3. ESP-NOW Peer MAC Address Configuration.*

The communication tests successfully demonstrated wireless command transmission, voltage selection, and telemetry exchange between the embedded controllers. Electrical measurements from the Power Management subsystem were displayed through the transmitter's web interface.

Although complete wireless battery charging could not be demonstrated due to limitations in the Power Receiver subsystem, the embedded communication system demonstrated its intended functionality during integrated bench testing.

