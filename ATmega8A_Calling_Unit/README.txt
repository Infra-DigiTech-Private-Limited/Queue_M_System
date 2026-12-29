MTT QMS CALLING UNIT 3 - Infra DigiTech Pvt. Ltd., Bengaluru
=============================================================

1) ATmega8A (same chip firmware for LED and TV units)
   ATmega8A_firmware/MTT_CU_ATmega8A_1MHz_LED_TV.hex   <- normal (old MTT settings)
     TL866: ATMEGA8A, Fuse Low 0x61, Fuse High 0x59, Lock 0xFF
     (internal 1 MHz, reset pin disabled - program in the 40-pin socket)
   ATmega8A_firmware/MTT_CU_ATmega8A_8MHz_LED_TV.hex   <- only with 8 MHz crystal
     Fuse Low 0xBF, Fuse High 0xD9
   ATmega8A_firmware/mtt_cu3.c  - source (avr-gcc), build notes inside

2) ESP8266 (choose by display type)
   TV  : ESP_TV_CU3/ESP_TV_CU3.ino    MQTT, Wi-Fi INFRADIGITECH, 192.168.0.200:1883
         userName "cu3", number 3
         Libraries: PubSubClient (Nick O'Leary), ArduinoJson 7.x
   LED : ESP_LED_CU3_old/ESP_LED_CU3_old.ino  original LED ESP code, HTTP, Wi-Fi DTCANARA, 192.168.0.200:80
         NEXT_X 3
   Board: Generic ESP8266 Module, 2400 baud to the ATmega.

3) LCD
   Power-on : " Infra DigiTech " / "   Pvt. Ltd.    "   (2 s)
   No link  : " Infra DigiTech " / "   Bengaluru    "
   Running  : "Token:<last called>"
              "Pen:<pending>  <typed digits>  <status>"
   Status (bottom-right):
     TV  : C = connected, D = disconnected (data stays on screen, as old MTT)
     LED : PD first after connecting, PC when the server reports the printer (as STM32)
   Token digits: TV 4, LED 3 (detected automatically from the ESP).

4) Keys
   0-9  type token     *  next call (Tokens End when pending is 0)
   #    random call of typed token, or repeat when nothing typed
   Keys locked 5 s after every call.
