#include <SPI.h>
#include <Ethernet.h>
#include <EthernetClient.h>
#include <LiquidCrystal.h>

// LCD: RS=PA15, RW=PB3, EN=PB4, D4=PB6, D5=PB7, D6=PB8, D7=PB9
LiquidCrystal lcd(PA15, PB3, PB4, PB6, PB7, PB8, PB9);

// NETWORK
byte mac[] = { 0xDE, 0xAD, 0xBE, 0xEF, 0xFE, 0x01 };

IPAddress ip(192, 168, 0, 201);
IPAddress gateway(192, 168, 0, 1);
IPAddress subnet(255, 255, 255, 0);
IPAddress dns(192, 168, 0, 1);
IPAddress server(192, 168, 0, 180);

const int SERVER_PORT = 8001;
const String DEVICE_NAME = "cu1";

// PINS
const int ROW_PINS[4] = {PB12, PB13, PB14, PB15};
const int COL_PINS[3] = {PA8, PA11, PA12};

const int W5500_CS  = PA4;
const int W5500_RST = PB0;

// KEYPAD
char keys[4][3] = {
  {'1', '2', '3'},
  {'4', '5', '6'},
  {'7', '8', '9'},
  {'*', '0', '#'}
};

// VARIABLES
String inputBuffer = "";
String lastToken = "--";
int pendingCount = 0;

unsigned long lastKeyTime = 0;
unsigned long lastStatusCheck = 0;

const unsigned long KEY_DEBOUNCE = 300;
const unsigned long INPUT_TIMEOUT = 5000;
const unsigned long STATUS_INTERVAL = 3000;

// LCD MAIN DISPLAY
void lcdReady() {
  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print("Token:");
  lcd.print(lastToken);

  lcd.setCursor(0, 1);
  lcd.print("Pending:");
  lcd.print(pendingCount);

  lcd.setCursor(15, 1);
  if (Ethernet.linkStatus() == LinkON) lcd.print("C");
  else lcd.print("D");
}

// LCD TOKEN INPUT
void lcdToken() {
  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print("Token No");

  lcd.setCursor(0, 1);
  lcd.print("(");

  int spaces = 4 - inputBuffer.length();
  if (spaces < 0) spaces = 0;

  for (int i = 0; i < spaces; i++) lcd.print(" ");

  lcd.print(inputBuffer);
  lcd.print(")");
}

// EXTRACT TOKEN FROM RESPONSE
String extractToken(String response) {
  int p1 = response.indexOf("\"prefix\":\"");
  int n1 = response.indexOf("\"token_number\":");

  if (p1 < 0 || n1 < 0) return "";

  p1 += 10;
  int p2 = response.indexOf("\"", p1);
  String prefix = response.substring(p1, p2);

  n1 += 15;
  int n2 = response.indexOf(",", n1);
  if (n2 < 0) n2 = response.indexOf("}", n1);

  String number = response.substring(n1, n2);
  number.trim();

  return prefix + number;
}

// COUNT PENDING TOKENS
int countPendingTokens(String response) {
  int count = 0;
  int pos = 0;

  while (true) {
    pos = response.indexOf("\"token_number\"", pos);
    if (pos < 0) break;
    count++;
    pos += 14;
  }

  return count;
}

void setup() {
  Serial.begin(9600);
  delay(3000);

  lcd.begin(16, 2);

  // STARTUP LOGO
  lcd.clear();
  lcd.setCursor(4, 0);
  lcd.print("Digitech");
  delay(3000);

  for (int i = 0; i < 4; i++) {
    pinMode(ROW_PINS[i], OUTPUT);
    digitalWrite(ROW_PINS[i], HIGH);
  }

  for (int i = 0; i < 3; i++) {
    pinMode(COL_PINS[i], INPUT_PULLUP);
  }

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
  delay(2000);

  Serial.println("STM32 QMS STARTING");
  Serial.print("IP: ");
  Serial.println(Ethernet.localIP());

  updatePendingStatus();
  lcdReady();
}

void loop() {
  if (millis() - lastStatusCheck > STATUS_INTERVAL && inputBuffer.length() == 0) {
    lastStatusCheck = millis();
    updatePendingStatus();
    lcdReady();
  }

  char key = readKeypad();

  if (key != 0) {
    Serial.print("KEY: ");
    Serial.println(key);
    processKey(key);
  }

  if (inputBuffer.length() > 0 && (millis() - lastKeyTime > INPUT_TIMEOUT)) {
    inputBuffer = "";
    lcdReady();
  }
}

void processKey(char key) {
  lastKeyTime = millis();

  if (key >= '1' && key <= '9') {
    if (inputBuffer.length() < 4) {
      inputBuffer += key;
      lcdToken();
    }
  }

  else if (key == '0') {
  if (inputBuffer.length() < 4) {
    inputBuffer += key;
    lcdToken();
  }
}

  else if (key == '*') {
    inputBuffer = "";
    sendNextCall();
  }

 else if (key == '#') {
  if (inputBuffer == "000") {
    inputBuffer = "";
    sendTvRefresh();
  }
  else if (inputBuffer.length() > 0) {
    sendCallToken(inputBuffer);
    inputBuffer = "";
  } else {
    sendRepeat();
  }
}
}

void sendNextCall() {

  updatePendingStatus();

  if (pendingCount <= 0) {
    lcd.clear();
    lcd.setCursor(3, 0);
    lcd.print("TOKEN END");
    delay(1500);
    lcdReady();
    return;
  }

  String body = "{\"device_name\":\"" + DEVICE_NAME + "\"}";
  String response = httpPost("/api/nextCall", body);

  String token = extractToken(response);
  if (token.length() > 0) lastToken = token;

  handleResponse();
}

void sendCallToken(String tokenNo) {
  String body = "{\"device_name\":\"" + DEVICE_NAME + "\",\"token\":" + tokenNo + "}";
  String response = httpPost("/api/randomCall", body);

  String token = extractToken(response);
  if (token.length() > 0) lastToken = token;

  handleResponse();
}

void sendRepeat() {
  String body = "{\"device_name\":\"" + DEVICE_NAME + "\"}";
  String response = httpPost("/api/repeatCall", body);

  String token = extractToken(response);
  if (token.length() > 0) lastToken = token;

  handleResponse();
}

void sendTvRefresh() {
  lcd.clear();
  lcd.setCursor(2, 0);
  lcd.print("TV REFRESH");

  String body = "{\"device_name\":\"" + DEVICE_NAME + "\"}";
  String response = httpPost("/api/tvRefresh", body);

  delay(1000);

  updatePendingStatus();
  lcdReady();
}


void handleResponse() {
  updatePendingStatus();
  lcdReady();
}

// UPDATE PENDING COUNT
void updatePendingStatus() {
  String path = "/api/uncalled/" + DEVICE_NAME;
  String response = httpGet(path);

  if (response.length() > 0) {
    pendingCount = countPendingTokens(response);
  }
}

// HTTP POST
String httpPost(String path, String body) {
  EthernetClient client;
  String result = "";

  if (!client.connect(server, SERVER_PORT)) {
    lcdReady();
    return "";
  }

  client.print("POST ");
  client.print(path);
  client.println(" HTTP/1.1");
  client.println("Host: 192.168.0.180:8001");
  client.println("Content-Type: application/json");
  client.print("Content-Length: ");
  client.println(body.length());
  client.println("Connection: close");
  client.println();
  client.print(body);

  unsigned long timeout = millis();

  while (client.available() == 0) {
    if (millis() - timeout > 5000) {
      client.stop();
      return "";
    }
  }

  while (client.available()) {
    result += (char)client.read();
  }

  client.stop();
  result.trim();

  Serial.println(result);
  return result;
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
    if (millis() - timeout > 3000) {
      client.stop();
      return "";
    }
  }

  while (client.available()) {
    result += (char)client.read();
  }

  client.stop();
  result.trim();

  Serial.println(result);
  return result;
}

// KEYPAD READ
char readKeypad() {
  for (int row = 0; row < 4; row++) {
    digitalWrite(ROW_PINS[row], LOW);
    delayMicroseconds(10);

    for (int col = 0; col < 3; col++) {
      if (digitalRead(COL_PINS[col]) == LOW) {
        if (millis() - lastKeyTime > KEY_DEBOUNCE) {
          while (digitalRead(COL_PINS[col]) == LOW) {
            delay(5);
          }

          digitalWrite(ROW_PINS[row], HIGH);
          return keys[row][col];
        }
      }
    }

    digitalWrite(ROW_PINS[row], HIGH);
  }

  return 0;
}