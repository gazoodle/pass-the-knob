# Battery bench

## 2026-12-16 — 600 mAh, first voltage check

The S3 ran the Knob OS battery diagnostic with the second ESP32 on factory
firmware. The dial showed GPIO 1 × 2 once a second. The USB boot log reported
4.76 V. Both paired readings below were taken with USB disconnected.

| Diagnostic uptime | Dial | Meter across battery pads | Dial minus meter |
| --- | ---: | ---: | ---: |
| First reading after unplugging, time unknown | 3.900 V | 3.93 V | −30 mV |
| 2,312 s (38 min 32 s) | 3.665 V | 3.73 V | −65 mV |

The last reading is a checkpoint before a planned power-off. Uptime includes
time on USB. Record the next boot separately. The initial charge and exact
unplug time are unknown, and this run used the diagnostic rather than Trivia.

Check the last digit on the next reading. The diagnostic doubles a whole
number of millivolts, so the reported 3.665 V needs confirmation.
