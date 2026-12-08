# DAC, ADC and Converter Measurements

Source: Charger 2 Final Report 404 (7).docx — ECEN 404 Final System Report §§5.3–5.4, 5.6.2. Extracted for repository documentation; original measurements and status labels retained.

### Table 5-13. Experimental DAC Voltage Calibration Results.

| Nominal Battery Voltage | DAC Digital Value | Measured DAC Output |
| --- | --- | --- |
| 36 V | 255 | 3.000 V |
| 48 V | 137 | 1.638 V |
| 52 V | 93 | 1.152 V |
| 60 V | 8 | 0.160 V |

### Table 5-15. Integrated Power Converter Output Voltage Results.

| Battery Mode | DAC Output | Target Charging Voltage | Measured Converter Output | Absolute Error |
| --- | --- | --- | --- | --- |
| 36 V | 3.000 V | 42.0 V | 41.4157 V | 1.39% |
| 48 V | 1.638 V | 54.6 V | 53.436 V | 2.13% |
| 52 V | 1.152 V | 58.8 V | 57.668 V | 1.93% |
| 60 V | 0.160 V | 67.2 V | 66.335 V | 1.29% |

![Figure 5-12. Target and Measured Power Converter Output Voltages.](Evidence/Target_vs_Measured_Converter_Output.png)

### Table 5-19. Input Voltage ADC Scaling and Operating Limits.

| Converter Input | Calculated ADC Voltage | Condition |
| --- | --- | --- |
| 19 V | 2.069 V | Lower operating limit |
| 24 V | 2.614 V | Nominal operation |
| 27 V | 2.941 V | Upper operating limit |

### Table 5-20. Preliminary Output Voltage Measurement Comparison.

| Battery Mode | Website Reading | Multimeter Reading | Approx. Error |
| --- | --- | --- | --- |
| 36 V | 41 V | 41 V | 0% |
| 48 V | 54 V | 53 V | 1.89% |
| 52 V | 58 V | 57 V | 1.75% |
| 60 V | 70 V | 66 V | 6.06% |

### Table 5-21. Calculated Output Current Sensor Voltage Relationship.

| Output Current | Calculated ADC Voltage |
| --- | --- |
| 0.00 A | 0.149 V |
| 0.05 A | 0.174 V |
| 0.10 A | 0.199 V |
| 0.25 A | 0.274 V |
| 0.50 A | 0.399 V |
| 1.00 A | 0.649 V |
| 1.75 A | 1.024 V |

![Figure 5-14. Calculated Output Current Sensor Characteristics.](Evidence/Calculated_Current_Sensor_Characteristics.png)

### Figure 5-23. Measured INA240 Response to Commanded Electronic-Load Current.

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

### Table 5-34. Power Management Integration Measurement Summary.

| Battery Mode | Measured DAC | Target Output | Measured Output | Error |
| --- | --- | --- | --- | --- |
| 36 V | 3.000 V | 42.0 V | 41.4157 V | 1.39% |
| 48 V | 1.638 V | 54.6 V | 53.436 V | 2.13% |
| 52 V | 1.152 V | 58.8 V | 57.668 V | 1.93% |
| 60 V | 0.160 V | 67.2 V | 66.335 V | 1.29% |


The converter responded to all four voltage selections. Relative to the target voltages listed in Table 5-34, the average absolute percentage error was approximately 1.68%, with a maximum error of 2.13%.
