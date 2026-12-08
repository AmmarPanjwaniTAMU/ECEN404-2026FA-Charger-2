# Receiver ESP32 PCB Pinout

Source: Charger 2 Final Report 404 (7).docx, revision dated 7 December 2026. Extracted from the team report; original results and limitations retained. This is documentation, not a replacement for the team final report.

## J2 connector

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

## Test points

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

## Power and programming

Unlike the transmitter PCB, the receiver PCB does not contain a dedicated voltage regulator. A regulated 3.3 V supply is provided through connector J2 by the Power Management subsystem. A 100 nF capacitor (C8) and a 10 µF capacitor (C9) provide local supply decoupling to reduce voltage fluctuations and electrical noise.

The receiver PCB utilizes the same programming and reset architecture as the transmitter PCB. SW1 controls the GPIO0 boot signal, while SW2 controls the ESP32 enable signal. Both signals utilize 10 kΩ pull-up resistors.

Connector J3 provides access to the UART transmit, receive, and ground connections for firmware programming and serial debugging.

Three analog input signals were incorporated into the receiver PCB to monitor the electrical operation of the charging system. These signals are VIN_ADC, VOUT_ADC, and IOUT_ADC, representing the converter input voltage, output voltage, and output current, respectively.

The receiver PCB controls the Power Management subsystem using DAC_OUT and RUN_CTRL. The DAC_OUT signal is generated using GPIO25, which supports the ESP32's internal digital-to-analog converter. This analog output adjusts the voltage reference supplied to the power converter according to the selected charging mode.

The RUN_CTRL signal is generated using GPIO27 and allows the receiver firmware to enable or disable converter operation. Additionally, the LTC_PGOOD signal is received through GPIO32 to monitor the power converter's operating status.

## Converter control

| Operating Condition | GPIO27 State | Expected Signal Voltage | Converter State |
| --- | --- | --- | --- |
| OFF | HIGH | ≈ 3.3 V | Disabled |
| Valid START | LOW | ≈ 0 V | Enabled |
| STOP | HIGH | ≈ 3.3 V | Disabled |
| Fault detected | HIGH | ≈ 3.3 V | Disabled |

![Receiver Schematic](Diagrams/Receiver_Schematic.png)

![Receiver Power Management Architecture](Diagrams/Receiver_Power_Management_Architecture.png)

![Receiver Layout](Diagrams/Receiver_Layout.png)

![Receiver 3D](Diagrams/Receiver_3D.png)

