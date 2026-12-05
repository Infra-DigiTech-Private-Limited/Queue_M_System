#include "SoftwareSerial.h"
#include "config.h"
#include "queue.h"
#include "pair.h"
#include <Wire.h>
#include <TimeLib.h>
#include <DS1307RTC.h>

HardwareTimer *MyTim = new HardwareTimer(TIM2);
SoftwareSerial espSerial(PC14, PC15);

FIFOQueue<Pair> displayQueue(TOTAL_LINES);

void initDisplay();
void addNewPair(int token, int counter);
void processRow(String row, int rowIndex);
void manageDigits();
void displayProcess();

long displayProcesTime;
String message, message2;
int messageFlag1, messageFlag2;

void processMessage(String mess) {
  if (mess.startsWith("DISP")) {
    int sepIndex = mess.indexOf("|");
    int token = mess.substring(4, sepIndex).toInt();
    int counter = mess.substring(sepIndex + 1).toInt();

    // check if still here
    int flag = 1;
    for (int i = 0; i < 2; i++) {
      if (displayQueue.at(i).token == token) {
        flag = 0;
        break;
      }
    }
    if (flag == 1) {
      addNewPair(token, counter);
    }
  }
}

void processMessage2(String mess) {
  if (mess.startsWith("AN")) {
    Serial.print(START_BYTE);
    Serial.print(mess);
    Serial.print(END_BYTE);
  } else if (mess.startsWith("RESET")) {
    NVIC_SystemReset();
  } else if (mess.startsWith("DISP")) {
    int sepIndex = mess.indexOf("|");
    int token = mess.substring(4, sepIndex).toInt();
    int counter = mess.substring(sepIndex + 1).toInt();
    int flag = 1;
    for (int i = 0; i < 2; i++) {
      if (displayQueue.at(i).token == token) {
        flag = 0;
        break;
      }
    }
    if (flag == 1) {
      addNewPair(token, counter);
    }
  } else if (mess.startsWith("SETDATE")) {
    String dt = mess.substring(7);  // after SETDATE
    int d = dt.substring(0, 2).toInt();
    int m = dt.substring(3, 5).toInt();
    int y = dt.substring(6, 10).toInt();
    int h = dt.substring(11, 13).toInt();
    int min = dt.substring(14, 16).toInt();
    int s = dt.substring(17, 19).toInt();
    tmElements_t tm;
    tm.Day = d;
    tm.Month = m;
    tm.Year = CalendarYrToTm(y);  // DS1307RTC expects year as offset from 1970, TimeLib uses 1970+offset, DS1307RTC uses 1970+offset-30
    tm.Hour = h;
    tm.Minute = min;
    tm.Second = s;
    if (RTC.write(tm)) {
      espSerial.print(START_BYTE);
      espSerial.print("DATE");
      espSerial.print(dt);
      espSerial.print(END_BYTE);
    } else {
      espSerial.print(START_BYTE);
      espSerial.print("DATEERROR");
      espSerial.print(END_BYTE);
    }
  } else if (mess.startsWith("GETDATE")) {
    tmElements_t tm;
    if (RTC.read(tm)) {
      String buf = "";
      buf += (tm.Day < 10 ? "0" : "");
      buf += String(tm.Day);
      buf += "/";
      buf += (tm.Month < 10 ? "0" : "");
      buf += String(tm.Month);
      buf += "/";
      buf += String(tmYearToCalendar(tm.Year));
      buf += "T";
      buf += (tm.Hour < 10 ? "0" : "");
      buf += String(tm.Hour);
      buf += ":";
      buf += (tm.Minute < 10 ? "0" : "");
      buf += String(tm.Minute);
      buf += ":";
      buf += (tm.Second < 10 ? "0" : "");
      buf += String(tm.Second);
      espSerial.print(START_BYTE);
      espSerial.print("DATE");
      espSerial.print(buf);
      espSerial.print(END_BYTE);
    } else {
      if (RTC.chipPresent()) {
        espSerial.println("The DS1307 is stopped.  Please run the SetTime");
        espSerial.println("example to initialize the time and begin running.");
        espSerial.println();
      } else {
        espSerial.println("DS1307 read error!  Please check the circuitry.");
        espSerial.println();
      }
      espSerial.print(START_BYTE);
      espSerial.print("DATEERROR");
      espSerial.print(END_BYTE);
    }
  }
}

void setup() {
  // put your setup code here, to run once:
  Serial.begin(9600);
  espSerial.begin(9600);
  // DEBUG_PRINTLN("starting the code");


  addNewPair(0, 0);
  addNewPair(0, 0);
  initDisplay();

  MyTim->setOverflow(1000, HERTZ_FORMAT);  // Set overflow to 1kHz
  MyTim->attachInterrupt(displayProcess);  // Attach the interrupt handler
  MyTim->resume();
}

void loop() {
  // put your main code here, to run repeatedly:
  // DEBUG_PRINTLN("starting the code");
  if ((millis() - displayProcesTime) > 400) {
    // announceProcess();
    manageDigits();
    displayProcesTime = millis();
  }
  if (Serial.available()) {
    char x = Serial.read();
    if (x == START_BYTE) {
      messageFlag1 = 1;
    } else if (x == END_BYTE) {
      messageFlag1 = 0;
      processMessage(message);
      message = "";
    } else if (messageFlag1 == 1) {
      message += x;
    }
  }
  if (espSerial.available()) {
    char x = espSerial.read();
    if (x == START_BYTE) {
      messageFlag2 = 1;
    } else if (x == END_BYTE) {
      messageFlag2 = 0;
      processMessage2(message2);
      message2 = "";
    } else if (messageFlag2 == 1) {
      message2 += x;
    }
  }
}
