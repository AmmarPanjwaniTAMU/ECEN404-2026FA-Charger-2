# ECEN 403 Software Control Subsystem

Source: Charger 2 Final Report 404 (7).docx, revision dated 7 December 2026. Extracted from the team report; original results and limitations retained. This is documentation, not a replacement for the team final report.

Historical prototype documentation; this describes the ECEN 403 design, not the final ECEN 404 implementation.

## 5. Software Control Subsystem

### 5.1 Subsystem Introduction

The Software Control subsystem is responsible for managing system operation, coordinating communication, and providing real-time feedback to the user. This subsystem is implemented using an ESP32 microcontroller programmed in the Arduino environment and serves as the central controller for the overall system. It interfaces directly with both the hardware components and the user-facing application, allowing for control of charging modes and monitoring of system conditions.

In addition to handling control signals, the subsystem enables user interaction through a mobile application developed in FlutterFlow. This creates a complete control loop where the user can send commands, the ESP32 processes those commands, and the system responds accordingly while continuously updating system status.

![ECEN403 Subsystem Block Diagram](Diagrams/ECEN403_Subsystem_Block_Diagram.png)

*Figure 5-1. Topology of Software System.*

### 5.2 Control Logic and Firmware

#### 5.2.1 System Control Approach

The control logic is implemented using a mode-based approach where the ESP32 operates in predefined states such as OFF and multiple charging modes. Each mode corresponds to a specific binary output across several GPIO pins. These outputs are used to control the behavior of the power subsystem, allowing the ESP32 to indirectly manage system operation without handling high-power signals directly.

This approach simplifies system design by reducing complexity and ensuring predictable behavior. Instead of using complex communication between subsystems, digital GPIO signals provide a straightforward method of control that is easy to debug and validate.

#### 5.2.2 Arduino Firmware Implementation

The firmware was developed using the Arduino IDE and is responsible for handling system logic, communication, and GPIO control. The ESP32 hosts endpoints such as /status and /set, which allow external devices to interact with the system.

The /status endpoint returns structured JSON data including the current mode, battery percentage, and charging state. The /set endpoint allows the user to change the system mode by sending a command value, which is then processed by the firmware and translated into GPIO outputs.

The firmware also manages internal state tracking, ensuring that system outputs remain consistent and that transitions between modes occur smoothly. Basic validation is implemented to prevent invalid commands from affecting system behavior.

![Report Figure 1410](Diagrams/Report_Figure_1410.png)

*Figure 5-2. Arduio Code snippet of LED Logic*

![Report Figure 1413](Diagrams/Report_Figure_1413.png)

*Figure 5-3. Arduino code snippet of JSON data storage*

#### 5.2.3 GPIO Output Implementation

GPIO pins are used as the primary interface between the ESP32 and the power subsystem. Each output pin represents a bit in a control signal, forming a binary pattern that determines the active mode. This method allows the ESP32 to control multiple system states using a small number of pins.

To validate this implementation, LEDs were connected to the GPIO outputs, allowing for visual confirmation of correct behavior. Each mode was tested to ensure that the correct binary pattern was produced and that outputs remained stable during operation.

![Report Figure 1424](Diagrams/Report_Figure_1424.png)

*Figure 5-4. GPIO OUTPUT / LED TEST SETUP*

#### 5.2.4 Mode Switching Implementation

The mode switching functionality was developed to allow the user to select the appropriate voltage profile for their electric scooter. Five operating modes were established, consisting of an OFF state and four nominal battery voltage selections of 36 V, 48 V, 52 V, and 60 V.

When a voltage mode is selected, the ESP32 processes the received command and updates the corresponding GPIO outputs. LEDs were used during initial development to represent the selected charging mode and provide visual confirmation that the control logic was functioning correctly.

The implementation established the foundation for communicating voltage selections to the Power Management subsystem. During ECEN 403, the primary objective was to verify the control logic independently before integrating it with the power conversion hardware during ECEN 404.

## 5.3 FlutterFlow Application Development

#### 5.3.1 Application Design

A mobile application prototype was developed using FlutterFlow to provide users with a convenient interface for interacting with the wireless scooter charging system. The application was designed to display the selected voltage mode, connection status, battery information, and charging state.

The interface also included controls that allowed users to select the appropriate scooter voltage profile and retrieve updated system information from the ESP32.

#### 5.3.2 API Communication

Communication between the application and the ESP32 was initially implemented using HTTP requests over a local Wi-Fi connection. The ESP32 operated as a wireless access point, allowing external devices to connect without requiring an external internet connection.

The firmware implemented two primary API endpoints, /status and /set. The /status endpoint returned system information in JSON format, while the /set endpoint processed user-selected voltage commands.

The application retrieved and processed the JSON response to update its displayed values. This implementation established the initial communication interface between the user and the embedded controller.

#### 5.3.3 Application Testing and Limitations

The application prototype was tested to verify that user commands could be transmitted to the ESP32 and that the corresponding voltage modes were correctly updated. Connection handling and status retrieval were also evaluated during development.

At this stage, the application primarily demonstrated the functionality of the user interface and communication logic. Actual voltage and current measurements from the Power Management subsystem required further hardware integration and calibration.

![Report Figure 1443](Diagrams/Report_Figure_1443.png)

*Figure 5-5. FlutterFlow Mobile Application Prototype*

![Report Figure 1446](Diagrams/Report_Figure_1446.png)

*Figure 5-6. ESP32 API Communication Test*

## 5.4 Initial ESP-NOW Communication

#### 5.4.1 Communication Protocol Selection

ESP-NOW was selected as the wireless communication protocol between the charging dock and scooter-mounted receiver. This protocol allows two ESP32 microcontrollers to communicate directly without requiring an external Wi-Fi network or internet connection.

ESP-NOW was selected because of its low-latency communication, compatibility with the selected microcontrollers, and ability to exchange control commands and system status information wirelessly.

#### 5.4.2 Communication Implementation

The communication architecture consists of two ESP32 microcontrollers. The transmitter ESP32 is responsible for receiving user commands, while the receiver ESP32 is responsible for interpreting charging commands and interfacing with the Power Management subsystem.

The intended communication structure allows voltage selections and charging commands to be transmitted to the receiver while charging information is returned to the transmitter for display on the user interface.

Further development and validation of this communication architecture with the custom PCBs and power management hardware were reserved for ECEN 404.

![ECEN403 ESP NOW Architecture](Diagrams/ECEN403_ESP_NOW_Architecture.png)

*Figure 5-7. Initial ESP-NOW Communication Architecture.*

## 5.5 Subsystem Testing and Validation

Validation during ECEN 403 focused on testing the individual functions of the Software Control subsystem before integration with the other subsystems. Testing was conducted using ESP32 development boards, the Arduino IDE serial monitor, GPIO-connected LEDs, and the mobile application prototype.

The voltage selection logic was validated by selecting different charging modes and observing the corresponding LED outputs. The local web server and JSON endpoints were developed to provide a communication interface for transmitting commands and retrieving system information.

The initial development established the foundation for the User Voltage Controller and App Charge Monitor requirements defined in Sections 3.2.1.2 and 3.2.1.3 of the Functional System Requirements document.

Full validation of actual charging voltages, current measurements, wireless communication reliability, and hardware protection mechanisms required integration with the remaining subsystems during ECEN 404.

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

*Table 5-1. ECEN 403 Software Control Subsystem Validation Results.*

## 5.6 Subsystem Conclusion and Takeaways

During ECEN 403, the Software Control subsystem established the foundation for user interaction, charging control, and wireless communication within the electric scooter charging system. The development of ESP32 firmware, GPIO-based voltage selection, JSON communication, and a Flutter Flow application prototype demonstrated the intended functionality of the subsystem.

The initial development also helped identify the hardware and software requirements necessary for full system integration. Although the prototype demonstrated voltage mode selection and basic system monitoring, actual charging voltage and current measurements required integration with the Power Management subsystem.

The primary objectives moving into ECEN 404 were to design and assemble custom ESP32 PCBs, establish reliable communication between the transmitter and receiver, implement converter control signals, improve the user interface, and incorporate fault detection and failsafe mechanisms. These improvements would allow the Software Control subsystem to transition from an independent prototype into an integrated charging controller.

