# Circuit diagrams — Wired QMS (Ethernet / W5500)

| # | Diagram | Sketch |
|---|---|---|
| 00 | [System overview](00-system-overview.svg) — server, switch, calling unit, LED display, door display | all |
| 01 | [Calling unit](01-calling-unit.svg) — STM32F103 + W5500 + 16×2 LCD + 4×3 keypad | `stm32_calling_unit`, `stm32_callingunt2_code` (same wiring) |
| 02 | [LED token display](02-led-display.svg) — STM32F103 + W5500 + segment drivers (7 × BC547) + digit drivers (ULN2803 → 4 × BC557) + 4-digit 7-segment | `wire_led_display` |
| 03 | [Door display](03-door-display.svg) — UNO + W5500 → display UNO over serial | `door_display_w550_network` |

![Overview](00-system-overview.svg)
![Calling unit](01-calling-unit.svg)
![LED display](02-led-display.svg)
![Door display](03-door-display.svg)

Pins come from the sketches. Pin numbers next to STM32 pins are LQFP48 package pins. Power supplies are not drawn, only the power symbols.

- **W5500:** SPI1 (PA5/PA6/PA7), CS PA4, RST PB0 on the STM32. On the UNO it uses D11/D12/D13, CS D10, RST D5.
- **LCD:** runs at 5 V, with V0 on a 10k contrast pot. RW is held LOW by PB3, so the LCD never drives the 3.3 V pins.
- **Display boards:** large LED digits need driver transistors or a ULN2803 on the board.

The diagrams are drawn by `LED_QMS/circuit/tools/gen_qms_circuits.py` (run it with the repo root as the argument).
