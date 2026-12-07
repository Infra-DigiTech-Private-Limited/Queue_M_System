# Wired QMS (Ethernet / W5500)

A wired Queue Management System. Calling units and token displays connect over Ethernet, using W5500 modules, to a central QMS server, which the code describes as a Raspberry Pi. The calling units send calls to the server through its HTTP API, and the displays check the server every few seconds for the latest token number.

```
[STM32 calling unit + keypad + LCD] ──┐
[STM32 4-digit LED display]  ─────────┼── Ethernet ──▶ [QMS server 192.168.0.180:8001]
[UNO door display (network)] ─────────┘
```

**Circuit diagrams:** [circuit/](circuit/): overview, calling unit, LED display and door display.

## Folders

| Folder | Board | Role |
|---|---|---|
| [stm32_calling_unit](stm32_calling_unit/) | STM32F103 + W5500 | Calling unit with 4×3 keypad and 16×2 LCD (basic version) |
| [stm32_callingunitcode2/stm32_callingunt2_code](stm32_callingunitcode2/stm32_callingunt2_code/) | STM32F103 + W5500 | Calling unit, **improved version**: shows fault messages, checks the printer status, and doesn't flicker |
| [wire_led_display](wire_led_display/) | STM32F103 + W5500 | 4-digit 7-segment token display |
| [wierd_door_display_2/door_display_w550_network](wierd_door_display_2/door_display_w550_network/) | Arduino UNO + W5500 | Network side of a door display: gets the token and sends it over serial to a second display UNO |

Use **one** of the two calling unit versions.

## Network settings

All devices use static IP addresses and the same server:

| Setting | Value |
|---|---|
| Server | `192.168.0.180`, port `8001` |
| Gateway / DNS | `192.168.0.1` |
| Subnet | `255.255.255.0` |

| Device | Default IP | Default MAC |
|---|---|---|
| Calling unit (either version) | `192.168.0.201` | `DE:AD:BE:EF:FE:01` |
| LED display | `192.168.0.230` | `DE:AD:BE:EF:70:01` |
| Door display | `192.168.0.220` | `DE:AD:BE:EF:DD:01` |

> **Each counter needs its own settings.** Every sketch is set to `DEVICE_NAME = "cu1"`. For each extra counter, change `DEVICE_NAME` (for example to `cu2` or `cu3`), and give every device a **different IP address and MAC**. A display shows the token for the `DEVICE_NAME` it is set to, so set it to the same name as its calling unit.

## Calling unit

### Keypad

| Keys | Action | API call |
|---|---|---|
| `*` | Call the next token. If no tokens are waiting, it shows `TOKEN END`. | `POST /api/nextCall` |
| `1234` then `#` | Call a specific token (up to 4 digits) | `POST /api/randomCall` |
| `#` (nothing typed) | Repeat the last call | `POST /api/repeatCall` |
| `000` then `#` | Refresh the TV display | `POST /api/tvRefresh` |

If no key is pressed for 5 seconds, the typed number is cleared.

### LCD

```
Token:A12
Pending:7      C
```

`C` means the Ethernet cable is connected and `D` means it is disconnected. The calling unit refreshes the pending count every 3 seconds from `GET /api/uncalled/<device>`.

### Improved version (`stm32_callingunt2_code`)

It adds the following:
- **Fault screens:**

  | Message | Meaning |
  |---|---|
  | `Awaiting Connection` | Ethernet cable unplugged |
  | `Server Disconnected` | The server didn't respond |
  | `Printer Offline` | The server reports a printer offline (`GET /api/printer-status` returns `"allOnline":false`) |

  A fault message appears only after **2 failed checks in a row**, so one dropped packet doesn't trigger it.
- **Keys are blocked during a fault** (`BLOCK_KEYS_WHEN_DOWN = true`), so the fault message stays on screen.
- **No flicker:** the LCD only redraws when something has changed.
- `USE_AWAITING_PRINTER_TEXT`: set this to `true` to show `Awaiting Printer` instead of `Printer Offline`.

If the server doesn't have the `/api/printer-status` endpoint (older server builds), the printer is assumed to be online.

### Wiring (STM32F103, both versions)

| Device | Pins |
|---|---|
| W5500 | SPI1 (PA5 SCK, PA6 MISO, PA7 MOSI), CS PA4, RST PB0 |
| 16×2 LCD | RS PA15, RW PB3, EN PB4, D4–D7 PB6, PB7, PB8, PB9 |
| Keypad rows 1–4 | PB12, PB13, PB14, PB15 |
| Keypad columns 1–3 | PA8, PA11, PA12 |

## LED display (`wire_led_display`)

Every 3 seconds it reads `GET /calling_units`, finds its `DEVICE_NAME`, and shows that counter's `previous_token` on a 4-digit 7-segment display. Leading zeros are hidden.

At power-up it shows `0000`. The first token it reads is treated as the starting point and is not shown. The display only changes when a **new** token is called.

| Signal | STM32 pins |
|---|---|
| Segments A–G | PB12, PB13, PB14, PB15, PA8, PA11, PA12 |
| Digits 1–4 | PA0, PA15, PB3, PB4 (HIGH = digit on) |
| W5500 | SPI1, CS PA4, RST PB0 |

## Door display (`door_display_w550_network`)

This UNO handles only the network side. Every 2 seconds it reads `GET /calling_units`, and when its counter's token changes, it sends the token as one line of text on **TX (D1)** at 9600 baud. At start-up it sends `00`. A **second UNO** then receives the token on its RX (D0) and drives the door display panel. **That second UNO's sketch is not included in this folder.**

| Device | UNO pins |
|---|---|
| W5500 | SPI (D11, D12, D13), CS D10, RST D5 |
| Display UNO | TX (D1) → display UNO RX (D0), GND → GND |

## Server API used

| Method | Path | Used by |
|---|---|---|
| POST | `/api/nextCall` `{"device_name"}` | Calling unit |
| POST | `/api/randomCall` `{"device_name","token"}` | Calling unit |
| POST | `/api/repeatCall` `{"device_name"}` | Calling unit |
| POST | `/api/tvRefresh` `{"device_name"}` | Calling unit |
| GET | `/api/uncalled/<device>` | Calling unit (pending count) |
| GET | `/api/printer-status` | Calling unit, improved version only |
| GET | `/calling_units` | LED display, door display |

## Libraries

- Ethernet (Arduino, W5500 support) and SPI
- LiquidCrystal (calling units)
- STM32duino core for the STM32F103 boards

## Note

An empty `New Text Document.txt` from the zip was left out.
