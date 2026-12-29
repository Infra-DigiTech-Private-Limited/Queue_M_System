/*
  QMS CALLING UNIT 3 - ESP8266 for TV display (MQTT)
  Used with the ATmega8A calling-unit firmware MTT_CU_ATmega8A_1MHz_LED_TV.hex
  (or MTT_CU_ATmega8A_8MHz_LED_TV.hex on boards with an 8 MHz crystal)
  Based on wifi-keypad-transmitter-temp (Atmega8). Changes:
    - userName "cu3", number 3
    - debug text no longer sent to the ATmega
    - sends (TYPE4) before CONT/DISC so the ATmega knows it is a TV unit
      (4-digit tokens, C/D letter) from power-on
  Board    : Generic ESP8266 Module
  Libraries: PubSubClient (Nick O'Leary), ArduinoJson 7.x (Benoit Blanchon)
*/

#include <ESP8266WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

// Update these with values suitable for your network.

const char* ssid = "INFRADIGITECH";
const char* password = "DIGITECH";
const char* mqtt_server = "192.168.0.200";
const char* userName = "cu3";      // <<< cuN for calling unit N
const char* Name = "Caller";
const int number = 3;               // <<< CALLING UNIT NUMBER
WiFiClient espClient;

PubSubClient client(espClient);
long lastMsg = 0;
char msg[50];
int value = 0;

void setup() {
  
  Serial.begin(2400);
  Serial.print("(TYPE4)(DISC       )");
//  Serial.print("xmppDz");
  setup_wifi();
  Serial.print("(TYPE4)(CONT       )");
  client.setServer(mqtt_server, 1883);
  client.setCallback(callback);
}

void setup_wifi() {

  delay(10);
  // We start by connecting to a WiFi network

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print("(TYPE4)(DISC       )");
  }

}

void callback(char* topic, byte* payload, unsigned int length) {
  JsonDocument doc;                                   // ArduinoJson 7
  if (deserializeJson(doc, payload, length)) return;  // bad JSON -> ignore
  // works whether the server sends numbers or strings
  String pending = doc["pending"].isNull()  ? "" : doc["pending"].as<String>();
  String prev    = doc["previous"].isNull() ? "" : doc["previous"].as<String>();
  Serial.print("(P");
  if(pending.length()<3){
    Serial.print(0);  
  }
  if(pending.length()<2){
    Serial.print(0);
  }
  Serial.print(pending);
  Serial.print(" ");
  Serial.print(prev);
  int remaining = 6-prev.length();
  for(int i=0;i<remaining;i++){
    Serial.print(" ");  
  }
  Serial.print(")");
}

void reconnect() {
  // Loop until we're reconnected
  while (!client.connected()) {
    // Attempt to connect
    if (client.connect(userName)) {
      // Once connected, publish an announcement...
      String registerString="";
      registerString+="{\"name\":\"";
      registerString+=Name;
      registerString+=number;
      registerString+="\"," ;
      registerString+="\"number\":";
      registerString+=number;
      registerString+=",\"type\":1,\"spec1\":\"calling unit\",\"spec2\":\"calling with keypad and missing tokens\"}";
      char buffer[150];
      registerString.toCharArray(buffer,150);
      client.publish("Register", buffer);
      // ... and resubscribe
      String subs = "";
      subs+=userName;
      subs+="/pending";
      client.subscribe(subs.c_str());
    } else {
      // Wait 5 seconds before retrying
      delay(5000);
    }
  }
}
int processFlag=0;
String message="";
void processJSON(){
//  StaticJsonBuffer<1024> jsonBuffer;
////  JsonObject &tempRoot = jsonBuffer.parseObject(message);
  String topic = "",fullTopic="callingUnit";
  String out="";
  if(message=="****"){
    topic = "nextCall";
    out = "{\"type\":3}";
  }
  else if(message=="####"){
    topic = "repeatCall";
    out = "{\"type\":5}";
  }
  else{
    topic="randomCall";
    out+="{\"type\":4,\"token\":"; 
    out+=message.toInt();
    out+="}";
  }
  fullTopic+="/";
  fullTopic+=userName;
  fullTopic+="/";
  fullTopic+=topic;
  fullTopic+="/";
  fullTopic+=number;
  client.publish(fullTopic.c_str(),out.c_str());
}
void processMessage(){
  char x= Serial.read();  
  if(x=='('){
     processFlag=1;
  }
  else if(x==')'){
    processFlag=0;  
    processJSON();
    message="";
  }
  else if(processFlag==1){
    message+=(const char)x;  
  }
}
void loop() {
  if(WiFi.status() != WL_CONNECTED){
    Serial.print("(TYPE4)(DISC       )");
    setup_wifi();  
    Serial.print("(TYPE4)(CONT       )");
  }
  
  if (!client.connected()) {
    Serial.print("(TYPE4)(DISC       )");
    reconnect();
    Serial.print("(TYPE4)(CONT       )");
  }
  client.loop();

  if(Serial.available())
    processMessage();
}
