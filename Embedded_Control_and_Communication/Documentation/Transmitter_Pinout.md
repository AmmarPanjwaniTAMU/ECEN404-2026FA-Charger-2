# Transmitter ESP32 PCB Pinout

Source: Charger 2 Final Report 404 (7).docx, revision dated 7 December 2026. Extracted from the team report; original results and limitations retained. This is documentation, not a replacement for the team final report.

## J2 and J3 connectors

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

## Test points

| Test Point | Signal | Purpose |
| --- | --- | --- |
| TP1 | 5V_AUX | Verify input supply |
| TP2 | 3V3 | Verify regulated output |
| TP3 | GND | Measurement reference |
| TP4 | EN | Reset and enable testing |
| TP5 | GPIO0_BOOT | Programming mode testing |
| TP6 | WPT_OK | Power transfer status testing |
| TP7 | WPT_FAULT | Fault signal testing |

## Power, programming, and status interfaces

The transmitter PCB receives a 5 V auxiliary supply through connector J2. The TLV62569DBVR synchronous buck converter (U2) steps this input down to approximately 3.3 V to supply the ESP32 microcontroller.

The converter circuit utilizes a 2.2 µH inductor, input and output capacitors, and a feedback resistor network consisting of R5 (453 kΩ) and R6 (100 kΩ). The feedback network determines the regulated output voltage. Additional 100 nF and 10 µF decoupling capacitors are connected to the 3.3 V supply to reduce voltage fluctuations and electrical noise.

Two push buttons were incorporated to support programming and resetting the ESP32. SW1 controls GPIO0, allowing the microcontroller to enter its programming mode, while SW2 controls the EN pin to reset the microcontroller. Both signals utilize 10 kΩ pull-up resistors.

A three-pin UART header (J3) provides access to the ESP32 transmit, receive, and ground connections. This allows firmware to be uploaded using an external USB-to-UART programmer and supports serial debugging during development.

Connector J2 provides the electrical interface between the transmitter controller and the Power Transmission subsystem. In addition to auxiliary power and ground, the connector provides WPT_OK and WPT_FAULT signals.

The WPT_OK signal is connected to GPIO35, while WPT_FAULT is connected to GPIO34. Both inputs incorporate 1 kΩ series resistors, 10 kΩ pull-down resistors, and 100 nF capacitors. These components provide defined default input states and help filter electrical noise.

## UART interface

| Arduino UNO | Transmitter ESP32 | Direction | Function |
| --- | --- | --- | --- |
| TX | GPIO3 (RX) | Arduino → ESP32 | Measurement data |
| RX | GPIO1 (TX) | ESP32 → Arduino | Control communication |
| GND | GND | Common | Ground reference |

![Transmitter Schematic](Diagrams/Transmitter_Schematic.png)

![Transmitter Layout](Diagrams/Transmitter_Layout.png)

![Transmitter 3D](Diagrams/Transmitter_3D.png)

