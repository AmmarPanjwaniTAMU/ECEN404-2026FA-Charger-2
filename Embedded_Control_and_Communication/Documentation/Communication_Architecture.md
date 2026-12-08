# Communication Architecture

Source: Charger 2 Final Report 404 (7).docx, revision dated 7 December 2026. Extracted from the team report; original results and limitations retained. This is documentation, not a replacement for the team final report.

### 4.1	Introduction

The integration between the base station ESP32 and the Power Transmission subsystem was necessary to establish communication between the user interface and the wireless power transmission hardware.

The ESP32 serves as the central communication controller within the base station, while the Arduino UNO manages the Power Transmission subsystem. During ECEN 404, the communication interface was modified from the originally planned GPIO-based approach to UART serial communication to support additional electrical measurements and system status information.

This integration allows Power Transmission information to be displayed alongside receiver-side charging measurements through a centralized web interface.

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

