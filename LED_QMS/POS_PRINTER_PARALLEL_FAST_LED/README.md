# LED QMS — POS Printer + Parallel LED Display

Firmware for the LED-based Queue Management System: a main LED token display that talks to a network POS printer, a parallel (mirror) display, and calling units.

**Circuit diagrams** (shared by both LED QMS variants): [../circuit/](../circuit/)

## Modules

| Folder | Board | Role | Static IP |
|---|---|---|---|
| `1_Main_Display_ESP/display_esp` | ESP8266 | Main LED display; issues tokens and prints tickets on the POS printer | 192.168.0.200 |
| `2_Parallel_Display_ESP/display_esp_parallel` | ESP8266 | Parallel LED display; mirrors token changes without printing duplicate tickets | 192.168.0.201 |
| `3_Calling_Unit_ESP/wifi-keypad-transmitter-parallel` | ESP8266 | Wi-Fi keypad caller; sends calls to the main and parallel displays | DHCP |
| `4_Calling_Unit_STM/caller` | STM32 | Keypad + LCD calling unit | — |

POS printer is expected at `192.168.0.100`, gateway `192.168.0.1`.

## Setup

1. Open each sketch folder in the Arduino IDE (ESP8266 core for modules 1–3, STM32 core for module 4).
2. Replace the Wi-Fi placeholders before flashing:
   - Modules 1 and 2: `WIFI_SSID` / `WIFI_PASS`
   - Module 3: `ssid` / `password`
3. Adjust IP addresses if your network differs.

### Libraries
- `TimeLib` (Paul Stoffregen) — display modules
- `ESP8266WiFi`, `EEPROM` — ESP8266 core
- `Keypad`, `LiquidCrystal` — STM32 calling unit
