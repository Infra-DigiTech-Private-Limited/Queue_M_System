#include <ESP8266WiFi.h>

#define START_BYTE '('  // Define START_BYTE as per your protocol
#define END_BYTE ')'    // Define END_BYTE as per your protocol
#define NEXT_X 3    // Define X for NEXTX response  <<< CALLING UNIT 3

const char* ssid = "DTCANARA";
const char* password = "DIGITECH";
const char* serverIP = "192.168.0.200";
const int serverPort = 80;

// const int cNumber = 1;


WiFiClient espClient;

int messageFlag = 0;
unsigned long lastSendTime = 0;
String message = "";
String outgoingMessage = "EMPTYC\n";
char connectionState;
bool connectFlag = false;

void processIncomingMessage(String incoming) {
  int elementIndex = NEXT_X - 1;
  String elements[30];
  int count = 0;
  Serial.println(incoming);
  connectionState = incoming.charAt(4);
  incoming = incoming.substring(5);
  Serial.println(incoming);
  
  int start = 0;
  int pos = incoming.indexOf(',');
  while (pos != -1 && count < 30) {
    elements[count++] = incoming.substring(start, pos);
    start = pos + 1;
    pos = incoming.indexOf(',', start);
  }
  
  if (count > elementIndex) {
    String selectedElement = elements[elementIndex];
    int separator = selectedElement.indexOf('|');
    if (separator != -1) {
      String pending = selectedElement.substring(0, separator);
      String previous = selectedElement.substring(separator + 1);
      
      while (pending.length() < 3) pending = "0" + pending;
      while (previous.length() < 6) previous += " ";
      
      Serial.print(START_BYTE);
      Serial.print(String("P")+connectionState+pending + " " + previous);
      Serial.print(END_BYTE);
    }
  }
}

void sendToServer() {
  // Serial.print("sending message to server: ");
  // Serial.print(outgoingMessage);
  espClient.setTimeout(5000);
  if (espClient.connect(serverIP, serverPort)) {
    espClient.print(outgoingMessage);
    String incoming = espClient.readStringUntil('\n');
    if (incoming.length() > 0) {
      // Process the response if received
      
      // if(!connectFlag){
        connectFlag = true;
        Serial.print(START_BYTE);
        Serial.print("CONT       ");
        Serial.print(END_BYTE);
      // }
      // else{
        processIncomingMessage(incoming);
      // }
    } else {
      // No response received within timeout
      Serial.print(START_BYTE);
      Serial.print("DISC       ");
      Serial.print(END_BYTE);
    }
    espClient.stop();
    outgoingMessage = "EMPTYC\n";  // Reset outgoing message
  }
  else{
    connectFlag = false;
    Serial.print(START_BYTE);
    Serial.print("DISC       ");
    Serial.print(END_BYTE);
  }
  lastSendTime = millis();
}

void setup() {
  Serial.begin(2400);
  Serial.print(START_BYTE);
  Serial.print("DISC       ");
  Serial.print(END_BYTE);
  setup_wifi();
  Serial.print(START_BYTE);
  Serial.print("CONT       ");
  Serial.print(END_BYTE);
}

void setup_wifi() {

  delay(10);
  // We start by connecting to a WiFi network
  Serial.println();
  Serial.print("Connecting to ");
  Serial.println(ssid);

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(START_BYTE);
    Serial.print("DISC       ");
    Serial.print(END_BYTE);
  }

  // Serial.println("");
  // Serial.println("WiFi connected");
  // Serial.println("IP address: ");
  // Serial.println(WiFi.localIP());
}


void processMessage() {
  message.trim();
  if (message == "****") {
    outgoingMessage = "NEXT" + String(NEXT_X) + "\n";
  } else if (message == "####") {
    outgoingMessage = "REP";
    outgoingMessage += NEXT_X;
    outgoingMessage += "\n";
  } else if (message.length()<4) {
    outgoingMessage = "AN" + message +"|"+ String(NEXT_X) + "\n";
  } else {
    outgoingMessage = "EMPTY\n";
  }
  message = "";
  sendToServer();
}



void loop() {
  if(WiFi.status() != WL_CONNECTED){
    Serial.print(START_BYTE);
    Serial.print("DISC       ");
    Serial.print(END_BYTE);
    setup_wifi();  
    Serial.print(START_BYTE);
    Serial.print("CONT       ");
    connectFlag = true;
    Serial.print(END_BYTE);
  }

  while (Serial.available()) {
    char incomingChar = Serial.read();

    if (incomingChar == START_BYTE) {
      messageFlag = 1;
      message = "";  // Reset message
    } else if (incomingChar == END_BYTE) {
      messageFlag = 0;
      processMessage();
    } else if (messageFlag == 1) {
      message += incomingChar;
    }
  }
  
  
  if (millis() - lastSendTime >= 2000) {
    sendToServer();
  }
}
