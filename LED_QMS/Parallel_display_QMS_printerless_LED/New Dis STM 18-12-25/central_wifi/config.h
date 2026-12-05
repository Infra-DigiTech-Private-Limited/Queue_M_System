#ifndef CONFIG

#define CONFIG

// device info
#define DEVICE_ADDRESS 0x11
#define SHELL_VERSION 1
#define SOFTWARE_VERSION 1
#define BUILT_WITH "Arduino"
#define LORA_FREQ 433E6

#define MAX_DEVICES 50

#define TIME_UNIT_MS 2000
#define TIME_UNIT_REGISTER (TIME_UNIT_MS * 25 / 100)
#define TIME_UNIT_COMM (TIME_UNIT_MS * 50 / 100)
#define TIME_UNIT_BC (TIME_UNIT_MS * 25 / 100)
#define TIME_UNIT_PER_DEVICE (TIME_UNIT_COMM / 50)
#define TIME_UNIT_PER_DEVICE_TYPE (TIME_UNIT_BC / 2)

#define PHASE_REGISTER 0
#define PHASE_WORKING 1
#define PHASE_BROADCAST 2

#define START_BYTE 'Z'
#define END_BYTE 'Y'

// debug info
#define DEBUG 1 // Set to 1 to enable debug, 0 to disable


#if DEBUG
  #define DEBUG_PRINT(x)    Serial.print(x)
  #define DEBUG_PRINTLN(x)  Serial.println(x)
#else
  #define DEBUG_PRINT(x)    // nothing
  #define DEBUG_PRINTLN(x)  // nothing
#endif

// display config
#define TOTAL_LINES 2
#define TOTAL_DIGITS 8


#define COUNTER_DIGITS 1
#define TOKEN_DIGITS 3

// Define individual digits
#define DIGIT_1 PA0
#define DIGIT_2 PA15
#define DIGIT_3 PB3
#define DIGIT_4 PB4
#define DIGIT_5 PB6
#define DIGIT_6 PB7
#define DIGIT_7 PB1
#define DIGIT_8 PC13
#define DIGIT_9 PB11
#define DIGIT_10 PA3
#define DIGIT_11 PA13
#define DIGIT_12 PA2
#define DIGIT_13 PA14

int digit(int n){
  int digits[] = {DIGIT_1,DIGIT_2,DIGIT_3,DIGIT_4,DIGIT_5,DIGIT_6,DIGIT_7,DIGIT_8};
  return digits[n];
}

int getCounterDigitPos(int nos, int pos){
  if(nos==1){
    if(pos==1){
      return 8;
    }
    else{
      return -1;
    }
  }
  else if(nos==2){
    if(pos==1){
      return 7;
    }
    else{
      return -1;
    }
  }
  else{
    return -1;
  }
}

int getTokenDigitPos(int nos, int pos){
  if(nos==1){
    if(pos==1){
      return 4;
    }
    else if(pos==2){
      return 5;
    }
    else if(pos==3){
      return 6;
    }
    else{
      return -1;
    }
  }
  else if(nos==2){
    if(pos==1){
      return 1;
    }
    else if(pos==2){
      return 2;
    }
    else if(pos==3){
      return 3;
    }
    else{
      return -1;
    }
  }
  else{
    return -1;
  }
}

#define NUMBER_OF_CALLERS 15

// Define CU addresses
#define CU1  0x31
#define CU2  0x32
#define CU3  0x33
#define CU4  0x34
#define CU5  0x35
#define CU6  0x36
#define CU7  0x37
#define CU8  0x38
#define CU9  0x39
#define CU10 0x3A
#define CU11 0x3B
#define CU12 0x3C
#define CU13 0x3D
#define CU14 0x3E
#define CU15 0x3F

// Define counter numbers for each CU address
#define CU1_COUNTER  1
#define CU2_COUNTER  2
#define CU3_COUNTER  3
#define CU4_COUNTER  4
#define CU5_COUNTER  5
#define CU6_COUNTER  6
#define CU7_COUNTER  7
#define CU8_COUNTER  8
#define CU9_COUNTER  9
#define CU10_COUNTER 10
#define CU11_COUNTER 11
#define CU12_COUNTER 12
#define CU13_COUNTER 13
#define CU14_COUNTER 14
#define CU15_COUNTER 15

// Macro to get the counter number from the CU address
#define GET_COUNTER(address) ( \
    (address == CU1)  ? CU1_COUNTER  : \
    (address == CU2)  ? CU2_COUNTER  : \
    (address == CU3)  ? CU3_COUNTER  : \
    (address == CU4)  ? CU4_COUNTER  : \
    (address == CU5)  ? CU5_COUNTER  : \
    (address == CU6)  ? CU6_COUNTER  : \
    (address == CU7)  ? CU7_COUNTER  : \
    (address == CU8)  ? CU8_COUNTER  : \
    (address == CU9)  ? CU9_COUNTER  : \
    (address == CU10) ? CU10_COUNTER : \
    (address == CU11) ? CU11_COUNTER : \
    (address == CU12) ? CU12_COUNTER : \
    (address == CU13) ? CU13_COUNTER : \
    (address == CU14) ? CU14_COUNTER : \
    (address == CU15) ? CU15_COUNTER : \
    -1 /* Return -1 or some error code if address is not found */ \
)


#endif
