# Parallel Display QMS — Printerless LED

Printerless version of the LED Queue Management System: a main LED token display mirrored to a parallel display, with Wi-Fi and STM32 calling units. No POS printer is used.

**Circuit diagrams** (shared by both LED QMS variants): [../circuit/](../circuit/)

## Modules

| Folder | Board | Role | Static IP |
|---|---|---|---|
| `1_Main_Display_ESP/display_esp` | ESP8266 | Main LED display; forwards token updates to the parallel display | 192.168.0.200 |
| `2_Parallel_Display_ESP/display_esp_parallel` | ESP8266 | Parallel LED display; mirrors the main display | 192.168.0.201 |
| `3_Calling_Unit_ESP/wifi-keypad-transmitter-parallel` | ESP8266 | Wi-Fi keypad caller; sends calls to the main and parallel displays | DHCP |
| `4_Calling_Unit_STM/caller` | STM32 | Keypad + LCD calling unit | — |
| `New Dis STM 18-12-25/central_wifi` | STM32 | New central display firmware (18-12-25) | — |

Gateway `192.168.0.1`.

## Setup

1. Open each sketch folder in the Arduino IDE (ESP8266 core for modules 1–3, STM32 core for the STM modules).
2. Replace the Wi-Fi placeholders before flashing:
   - Modules 1 and 2: `WIFI_SSID` / `WIFI_PASS`
   - Module 3: `ssid` / `password`
3. Adjust IP addresses if your network differs.
