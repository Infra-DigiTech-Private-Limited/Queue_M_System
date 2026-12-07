# Circuit diagrams — LED QMS (Wi-Fi)

These diagrams cover both variants, `POS_PRINTER_PARALLEL_FAST_LED` and `Parallel_display_QMS_printerless_LED`. The two use the same hardware.

| # | Diagram | Sketches |
|---|---|---|
| 00 | [System overview](00-system-overview.svg) — calling units, main and parallel displays, POS printer, variant table | all |
| 01 | [Calling unit](01-calling-unit.svg) — STM32 keypad + LCD ⇄ ESP8266 (USART1, 2400 baud) | `4_Calling_Unit_STM/caller` + `3_Calling_Unit_ESP/wifi-keypad-transmitter-parallel` |
| 02 | [Token display](02-display-unit.svg) — ESP8266 ⇄ STM32 `central_wifi` (PC14/PC15, 9600 baud) → segment drivers (7 × BC547) + digit drivers (ULN2803 → 8 × BC557) → 8 common-anode 12 V digits + DS1307 | `1_Main_Display_ESP` or `2_Parallel_Display_ESP` + `New Dis STM 18-12-25/central_wifi` |

![Overview](00-system-overview.svg)
![Calling unit](01-calling-unit.svg)
![Token display](02-display-unit.svg)

Pins come from the sketches. Pin numbers next to STM32 pins are LQFP48 package pins. Power supplies are not drawn, only the power symbols.

Display drivers (02, same as the 3-digit countdown timer): each segment pin → 4.7 kΩ pull-up to 3.3 V → 10 kΩ → BC547 base, collector → 1 kΩ → segment. Each digit pin → ULN2803 → 4.7 kΩ → BC557 base, emitter +12 V, collector → digit common anode. Pin HIGH = segment on and pin HIGH = digit on, so the firmware is unchanged.

> **Check on the display board:** `central_wifi` uses the `Wire` library for the DS1307. On the Blue Pill, `Wire` uses PB6 (SCL) and PB7 (SDA) by default, but the same sketch drives DIGIT 5 and DIGIT 6 on PB6 and PB7. To fix this, move the RTC to I2C2 (PB10/PB11) or move those two digits to free pins.

## Editing

[`tools/gen_qms_circuits.py`](tools/gen_qms_circuits.py) draws these diagrams and the ones in `wired_qms_sysyem/circuit/`:

```
python3 LED_QMS/circuit/tools/gen_qms_circuits.py .
```
