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

## 2026-12-17 — 600 mAh, interrupted observation

The knob was switched on at about 07:30 and the screen was blank when checked
at 10:40. The 3 h 10 min observation window gives an upper bound on how long
the display stayed on. The time and cause of the blank screen are unknown.

USB charging began before the cell voltage was measured. Record subsequent
readings separately. The cell voltage when the screen went blank is unknown.

### After charging, USB disconnected

| State | Meter across battery pads | Dial | Dial minus meter |
| --- | ---: | ---: | ---: |
| Switched off | 3.74 V | — | — |
| Switched on | 3.68 V | 3.622 V | −58 mV |
| 400 s (6 min 40 s) | 3.61 V | 3.57 V | −40 mV |
| 506 s (8 min 26 s), just before manual switch-off | — | 3.507 V | — |

The meter reading fell by 60 mV when the knob was switched on.
The reported 3.507 V also has an odd millivolt digit. Keep it as reported
pending confirmation. No paired meter reading was reported at switch-off.

### After resting and switching back on

| State | Meter across battery pads | Dial | Dial minus meter |
| --- | ---: | ---: | ---: |
| Switched off, rest duration unconfirmed | 3.66 V | — | — |
| Switched back on | 3.61 V | 3.54 V | −70 mV |

The meter reading fell by 50 mV on restart. At the same 3.61 V meter reading
the dial showed 3.57 V at 400 s in the previous run.

### 2026-12-17 — battery icon diagnostic, 600 mAh

The owner confirmed the dial switched between the USB bolt and battery icon.

| Power source | Meter across battery pads | Dial (GPIO 1 × 2) | Dial minus meter |
| --- | ---: | ---: | ---: |
| Battery after unplugging | 3.85 V | 3.74 V | −110 mV |
| USB | 4.03 V | 4.53 V | +500 mV |

The 4.35 V USB threshold distinguished these two states. Exclude the USB
reading from cell calibration because the dial measures the supply rail.
The owner saw two bars after unplugging. The reported 3.74 V would select
one bar under the diagnostic's thresholds. Whether the icon and voltage
were observed on the same refresh is unknown.

### Later battery check before switch-off

With USB disconnected and the knob running, the meter read 4.05 V and the
dial showed 3.998 V (52 mV lower). The owner had seen the icon alternate
between three and four bars. The fourth bar appears above 4.000 V.

After switch-off, the meter settled at 4.07 V, up 20 mV from the running
reading of 4.05 V.
