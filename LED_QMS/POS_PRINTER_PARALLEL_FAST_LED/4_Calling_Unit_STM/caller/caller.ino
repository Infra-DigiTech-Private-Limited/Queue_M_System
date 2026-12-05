#include <Keypad.h>
#include <LiquidCrystal.h>

#include "config.h"


const byte ROWS = 4; //four rows 
const byte COLS = 3; //four columns

int currentState;

char hexaKeys[ROWS][COLS] = {
  {'1','2','3'},
  {'4','5','6'},
  {'7','8','9'},
  {'*','0','#'}
};


byte rowPins[ROWS] = {PB12,PB13,PB14,PB15}; //connect to the row pinouts of the keypad
byte colPins[COLS] = {PA8,PA11,PA12}; //connect to the column pinouts of the keypad

//initialize an instance of class NewKeypad
Keypad customKeypad = Keypad( makeKeymap(hexaKeys), rowPins, colPins, ROWS, COLS); 
 

String pending="0",token="",previous="N/A";
int printerFlag;


const int rs = PA15, en = PB4, d4 = PB6, d5 = PB7, d6 = PB8, d7 = PB9, rw = PB3;
LiquidCrystal lcd(rs, en, d4, d5, d6, d7);
unsigned long previousPressTime;


void showLCD(){
  if(currentState==1){
    lcd.begin(16, 2);
    lcd.clear();
    lcd.setCursor(0, 0); 
    lcd.print("Token:");
    lcd.print(previous);
    
    lcd.setCursor(0, 1); 
    lcd.print("Pen:");
    lcd.print(pending);
    
    
    lcd.setCursor(9, 1);
    lcd.print(token);
    
    lcd.setCursor(14, 1);
    if(printerFlag){
      lcd.print("PC");
    } 
    else{
      lcd.print("PD");
    }
  }
  else{
    lcd.begin(16, 2);
    lcd.clear();
    lcd.setCursor(0, 0); 
    lcd.print("Awaiting");
    lcd.setCursor(0, 1); 
    lcd.print("Connection");
  }
}

unsigned long lcdTime;
int lcdDelay=5000;
String message;
int messageFlag;

void processMessage(){
  message.trim();
  DEBUG_PRINT("received the message: ");
  DEBUG_PRINTLN(message);
  if(message=="CONT"){
    currentState=1;
    showLCD();
  }
  else if(message=="DISC"){
    currentState=0;
    showLCD();
  }
  else if(message.startsWith("P")){
    DEBUG_PRINT("processing Pending: ");
    DEBUG_PRINTLN(message.substring(2,5));
    char x = message.charAt(1);
    printerFlag = (x=='C');
    pending = "";
    pending+=message.substring(2,5).toInt();
    if(pending.startsWith("-")){
      pending = "0";
    }
    DEBUG_PRINT(pending);
    DEBUG_PRINT("processing Previous: ");
    DEBUG_PRINTLN(message.substring(6));
    previous = message.substring(6);
  }
}
void processKeypad(){
  char customKey = customKeypad.getKey();
  if (customKey){
    if((millis()-previousPressTime)>5000){
      DEBUG_PRINTLN(customKey);
      if(customKey=='*'){
        if(pending.toInt()!=0){
          DEBUG_PRINTLN("next call");
          Serial.println("(****)");
          previousPressTime = millis();
        }
        else{
          lcd.clear();
          lcd.setCursor(3, 0); 
          lcd.print("Tokens End");
          // lcd.print(previous);
          delay(2000);
          showLCD();
        }
      }
      else if(customKey=='#'){
        if(token!=""){
          DEBUG_PRINTLN("random call");
          Serial.println("("+token+")");
          token = "";
          previousPressTime = millis();
        }
        else{
          DEBUG_PRINTLN("repeat call");
          Serial.println("(####)");
          previousPressTime = millis();
        }
      }
      else{
        if(token.length()==3){
          token="";
        }
        token+=customKey;
        showLCD();
      }
    }
  }
}

void setup() {
  pinMode(rw,OUTPUT);
  digitalWrite(rw,LOW);
  
  Serial.begin(2400);

  DEBUG_PRINTLN("program init");

  lcd.begin(16, 2);
  lcd.clear();
  lcd.setCursor(4, 0); 
  lcd.print("Digitech");
  delay(1000);
  lcd.clear();
  showLCD();
}





void loop() {
  if(Serial.available()){
    char x = Serial.read();
    if(x=='('){
      messageFlag = 1;
    }
    else if(x==')'){
      messageFlag = 0;
      processMessage();
      message = "";
    }
    else if(messageFlag==1){
      message+=x;
    }
  }

  if((millis()-lcdTime)>lcdDelay){
    lcdTime = millis();
    showLCD();
  }

  processKeypad();
}
