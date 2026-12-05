#ifndef CONFIG

#define CONFIG

// device info
#define DEVICE_ADDRESS 0x33
#define SHELL_VERSION 1
#define SOFTWARE_VERSION 1
#define BUILT_WITH "Arduino"
#define LORA_FREQ 433E6

#define GATEWAY_ADDRESS 0x11

#define STATE_UNREGISTERED 0
#define STATE_REGISTER_MESSAGE_RECEIVED 1
#define STATE_REGISTER_MESSAGE_SENT 2
#define STATE_REGISTERED 3
// #define STATE_UNREGISTERED 0

#define TIME_UNIT_MS 2000
#define TIME_UNIT_REGISTER (TIME_UNIT_MS * 25 / 100)
#define TIME_UNIT_COMM (TIME_UNIT_MS * 75 / 100)
#define TIME_UNIT_PER_DEVICE (TIME_UNIT_COMM / 50)


#define START_BYTE '('
#define END_BYTE ')'

// debug info
#define DEBUG 1 // Set to 1 to enable debug, 0 to disable

#if DEBUG
  #define DEBUG_PRINT(x)    Serial.print(x)
  #define DEBUG_PRINTLN(x)  Serial.println(x)
#else
  #define DEBUG_PRINT(x)    // nothing
  #define DEBUG_PRINTLN(x)  // nothing
#endif


#endif
