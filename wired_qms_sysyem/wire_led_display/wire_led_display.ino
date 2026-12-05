#include <SPI.h>
#include <Ethernet.h>
#include <EthernetClient.h>

// SEGMENTS
#define SEG_A PB12
#define SEG_B PB13
#define SEG_C PB14
#define SEG_D PB15
#define SEG_E PA8
#define SEG_F PA11
#define SEG_G PA12

// DIGITS
#define DIGIT_1 PA0
#define DIGIT_2 PA15
#define DIGIT_3 PB3
#define DIGIT_4 PB4

int segPins[7] = {SEG_A, SEG_B, SEG_C, SEG_D, SEG_E, SEG_F, SEG_G};
int digitPins[4] = {DIGIT_1, DIGIT_2, DIGIT_3, DIGIT_4};

// Common cathode
byte numbers[10][7] = {
  {1,1,1,1,1,1,0}, // 0
  {0,1,1,0,0,0,0}, // 1
  {1,1,0,1,1,0,1}, // 2
  {1,1,1,1,0,0,1}, // 3
  {0,1,1,0,0,1,1}, // 4
  {1,0,1,1,0,1,1}, // 5
  {1,0,1,1,1,1,1}, // 6
  {1,1,1,0,0,0,0}, // 7
  {1,1,1,1,1,1,1}, // 8
  {1,1,1,1,0,1,1}  // 9
};

// NETWORK
byte mac[] = {0xDE,0xAD,0xBE,0xEF,0x70,0x01};

IPAddress ip(192,168,0,230);
IPAddress gateway(192,168,0,1);
IPAddress subnet(255,255,255,0);
IPAddress dns(192,168,0,1);
IPAddress server(192,168,0,180);

#define W5500_CS  PA4
#define W5500_RST PB0

const int SERVER_PORT = 8001;
const String DEVICE_NAME = "cu1";

int displayNumber = 0;
int lastToken = 999999;
bool firstRead = true;

unsigned long lastApiCheck = 0;
const unsigned long API_INTERVAL = 3000;

// DISPLAY FUNCTIONS
void allDigitsOff() {
  for (int i = 0; i < 4; i++) {
    digitalWrite(digitPins[i], LOW);
  }
}

void allSegmentsOff() {
  for (int i = 0; i < 7; i++) {
    digitalWrite(segPins[i], LOW);
  }
}

void setSegments(int num) {
  for (int i = 0; i < 7; i++) {
    digitalWrite(segPins[i], numbers[num][i] ? HIGH : LOW);
  }
}

void showDigit(int num, int digit) {
  allDigitsOff();
  setSegments(num);
  digitalWrite(digitPins[digit], HIGH);
  delayMicroseconds(800);
}

void showBlank(int digit) {
  allDigitsOff();
  allSegmentsOff();
  digitalWrite(digitPins[digit], HIGH);
  delayMicroseconds(800);
}

// startup 0000, after token hide leading zeros
void showNumber(int num) {
  if (num < 0) num = 0;
  if (num > 9999) num = 9999;

  if (num == 0) {
    showDigit(0, 0);
    showDigit(0, 1);
    showDigit(0, 2);
    showDigit(0, 3);
  }
  else if (num < 10) {
    showBlank(0);
    showBlank(1);
    showBlank(2);
    showDigit(num, 3);
  }
  else if (num < 100) {
    showBlank(0);
    showBlank(1);
    showDigit((num / 10) % 10, 2);
    showDigit(num % 10, 3);
  }
  else if (num < 1000) {
    showBlank(0);
    showDigit((num / 100) % 10, 1);
    showDigit((num / 10) % 10, 2);
    showDigit(num % 10, 3);
  }
  else {
    showDigit((num / 1000) % 10, 0);
    showDigit((num / 100) % 10, 1);
    showDigit((num / 10) % 10, 2);
    showDigit(num % 10, 3);
  }
}

// PARSE TOKEN
int extractToken(String response) {
  int devPos = response.indexOf("\"device_name\":\"" + DEVICE_NAME + "\"");
  if (devPos < 0) return -1;

  int tokenPos = response.indexOf("\"previous_token\":", devPos);
  if (tokenPos < 0) return -1;

  tokenPos += 17;

  int endPos = response.indexOf(",", tokenPos);
  if (endPos < 0) endPos = response.indexOf("}", tokenPos);

  String tokenStr = response.substring(tokenPos, endPos);
  tokenStr.trim();

  if (tokenStr == "null" || tokenStr.length() == 0) return 0;

  return tokenStr.toInt();
}

// HTTP GET
String httpGet(String path) {
  EthernetClient client;
  String result = "";

  if (!client.connect(server, SERVER_PORT)) {
    return "";
  }

  client.print("GET ");
  client.print(path);
  client.println(" HTTP/1.1");
  client.println("Host: 192.168.0.180:8001");
  client.println("Connection: close");
  client.println();

  unsigned long timeout = millis();

  while (client.available() == 0) {
    showNumber(displayNumber);

    if (millis() - timeout > 1200) {
      client.stop();
      return "";
    }
  }

  while (client.available()) {
    result += (char)client.read();
    showNumber(displayNumber);
  }

  client.stop();
  return result;
}

void updateTokenFromServer() {
  String response = httpGet("/calling_units");

  if (response.length() > 0) {
    int token = extractToken(response);

    if (firstRead) {
      lastToken = token;
      firstRead = false;
      return;
    }

    if (token >= 0 && token != lastToken) {
      lastToken = token;
      displayNumber = token;
    }
  }
}

void setup() {
  Serial.begin(9600);

  for (int i = 0; i < 7; i++) pinMode(segPins[i], OUTPUT);
  for (int i = 0; i < 4; i++) pinMode(digitPins[i], OUTPUT);

  allDigitsOff();
  allSegmentsOff();

  displayNumber = 0;
  lastToken = 999999;
  firstRead = true;
  


  pinMode(W5500_CS, OUTPUT);
  digitalWrite(W5500_CS, HIGH);

  pinMode(W5500_RST, OUTPUT);
  digitalWrite(W5500_RST, LOW);
  delay(200);
  digitalWrite(W5500_RST, HIGH);
  delay(500);

  SPI.begin();
  SPI.setClockDivider(SPI_CLOCK_DIV4);

  Ethernet.init(W5500_CS);
  Ethernet.begin(mac, ip, dns, gateway, subnet);
  delay(1000);

  //updateTokenFromServer();
}

void loop() {
  showNumber(displayNumber);

  if (millis() - lastApiCheck > API_INTERVAL) {
   lastApiCheck = millis();
    updateTokenFromServer();
  }
  
}