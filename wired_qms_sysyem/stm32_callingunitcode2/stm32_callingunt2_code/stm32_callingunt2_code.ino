#include <SPI.h>
#include <Ethernet.h>
#include <EthernetClient.h>
#include <LiquidCrystal.h>
#include <string.h>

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

// ================================================================
// SYSTEM STATUS
// ================================================================
enum SysStatus {
  SYS_OK = 0,
  SYS_NO_LINK,        // Ethernet cable unplugged  -> "Awaiting Connection"
  SYS_NO_SERVER,      // Raspberry Pi off / no HTTP -> "Server Disconnected"
  SYS_NO_PRINTER      // Printer not reachable      -> "Printer Offline"
};

SysStatus sysStatus     = SYS_OK;
SysStatus lastDrawn     = (SysStatus)-1;   // forces first draw

// Set true to display "Awaiting / Printer" instead of "Printer / Offline"
const bool USE_AWAITING_PRINTER_TEXT = false;

// Set false if you want the keypad to stay live while disconnected
const bool BLOCK_KEYS_WHEN_DOWN = true;

// How many consecutive failures before we declare a fault.
// Stops a single dropped packet from flashing an alarm on screen.
const int FAIL_THRESHOLD = 2;
int serverFailCount  = 0;
int printerFailCount = 0;

// VARIABLES
String inputBuffer = "";
String lastToken = "--";
int pendingCount = 0;

unsigned long lastKeyTime = 0;
unsigned long lastStatusCheck = 0;

const unsigned long KEY_DEBOUNCE = 300;
const unsigned long INPUT_TIMEOUT = 5000;
const unsigned long STATUS_INTERVAL = 3000;

// Cached copy of what is currently on the LCD, so we only redraw
// when something actually changed (kills the 3-second flicker).
String   drawnToken   = "";
int      drawnPending = -1;
char     drawnLink    = ' ';

// ================================================================
// LCD HELPERS
// ================================================================

// Print a string horizontally centred on a 16-char row
void lcdCentre(const char *text, int row) {
  int len = strlen(text);
  int col = (16 - len) / 2;
  if (col < 0) col = 0;
  lcd.setCursor(col, row);
  lcd.print(text);
}

// Two-line centred status message
void lcdStatusMessage(const char *l1, const char *l2) {
  lcd.clear();
  lcdCentre(l1, 0);
  lcdCentre(l2, 1);
}

// Draw whichever fault message matches the current status
void lcdFault(SysStatus s) {
  switch (s) {
    case SYS_NO_LINK:
      lcdStatusMessage("Awaiting", "Connection");
      break;

    case SYS_NO_SERVER:
      lcdStatusMessage("Server", "Disconnected");
      break;

    case SYS_NO_PRINTER:
      if (USE_AWAITING_PRINTER_TEXT) lcdStatusMessage("Awaiting", "Printer");
      else                           lcdStatusMessage("Printer", "Offline");
      break;

    default:
      break;
  }
}

// LCD MAIN DISPLAY
void lcdReady() {
  char link = (Ethernet.linkStatus() == LinkON) ? 'C' : 'D';

  // Nothing changed since the last draw -> leave the panel alone
  if (lastDrawn == SYS_OK &&
      drawnToken == lastToken &&
      drawnPending == pendingCount &&
      drawnLink == link) {
    return;
  }

  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print("Token:");
  lcd.print(lastToken);

  lcd.setCursor(0, 1);
  lcd.print("Pending:");
  lcd.print(pendingCount);

  lcd.setCursor(15, 1);
  lcd.print(link);

  lastDrawn    = SYS_OK;
  drawnToken   = lastToken;
  drawnPending = pendingCount;
  drawnLink    = link;
}

// Single entry point for "put the right thing on the screen"
void refreshDisplay() {
  if (sysStatus == SYS_OK) {
    lcdReady();
  } else {
    if (lastDrawn != sysStatus) {      // only redraw on state change
      lcdFault(sysStatus);
      lastDrawn = sysStatus;
      // invalidate the ready-screen cache so it repaints on recovery
      drawnToken   = "";
      drawnPending = -1;
      drawnLink    = ' ';
    }
  }
}

// ================================================================
// RESPONSE PARSING
// ================================================================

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

// ================================================================
// SETUP
// ================================================================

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

  // Show "Awaiting Connection" straight away while the PHY settles,
  // instead of a blank screen.
  lcdStatusMessage("Awaiting", "Connection");
  lastDrawn = SYS_NO_LINK;

  Ethernet.begin(mac, ip, dns, gateway, subnet);
  delay(2000);

  Serial.println("STM32 QMS STARTING");
  Serial.print("IP: ");
  Serial.println(Ethernet.localIP());

  checkSystemStatus();
  refreshDisplay();
}

// ================================================================
// MAIN LOOP
// ================================================================

void loop() {
  if (millis() - lastStatusCheck > STATUS_INTERVAL && inputBuffer.length() == 0) {
    lastStatusCheck = millis();
    checkSystemStatus();
    refreshDisplay();
  }

  char key = readKeypad();

  if (key != 0) {
    Serial.print("KEY: ");
    Serial.println(key);

    if (sysStatus != SYS_OK && BLOCK_KEYS_WHEN_DOWN) {
      // Swallow the keypress and re-assert the fault message so the
      // operator gets immediate feedback about why nothing happened.
      inputBuffer = "";
      lastKeyTime = millis();
      lastDrawn = (SysStatus)-1;
      refreshDisplay();
    } else {
      processKey(key);
    }
  }

  if (inputBuffer.length() > 0 && (millis() - lastKeyTime > INPUT_TIMEOUT)) {
    inputBuffer = "";
    refreshDisplay();
  }
}

// ================================================================
// STATUS CHECK  —  runs the three tests in order of severity
// ================================================================

void checkSystemStatus() {

  // ---- 1. Physical link -------------------------------------------------
  // LinkOFF = cable unplugged / switch dead. LinkUNKNOWN means the W5500
  // couldn't be read at all, which is also a fault worth showing.
  EthernetLinkStatus link = Ethernet.linkStatus();

  if (link == LinkOFF) {
    sysStatus = SYS_NO_LINK;
    serverFailCount = 0;
    printerFailCount = 0;
    pendingCount = 0;
    return;
  }

  // ---- 2. Server reachable ---------------------------------------------
  // Doubles as the pending-count refresh, so no extra request.
  String path = "/api/uncalled/" + DEVICE_NAME;
  String response = httpGet(path);

  if (response.length() == 0) {
    serverFailCount++;
    if (serverFailCount >= FAIL_THRESHOLD) {
      sysStatus = SYS_NO_SERVER;
      pendingCount = 0;
      return;
    }
    return;                       // tolerate a single blip, keep old state
  }

  serverFailCount = 0;
  pendingCount = countPendingTokens(response);

  // ---- 3. Printer online ------------------------------------------------
  String pstat = httpGet("/api/printer-status");

  // If the endpoint is missing (older server build) the reply won't contain
  // "allOnline" at all — in that case assume OK rather than alarming.
  if (pstat.indexOf("\"allOnline\":false") >= 0) {
    printerFailCount++;
    if (printerFailCount >= FAIL_THRESHOLD) {
      sysStatus = SYS_NO_PRINTER;
      return;
    }
    return;
  }

  printerFailCount = 0;
  sysStatus = SYS_OK;
}

// ================================================================
// KEY HANDLING
// ================================================================

void processKey(char key) {
  lastKeyTime = millis();

  if (key >= '0' && key <= '9') {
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

  // The entry screen replaced whatever was drawn, so force a repaint next time
  lastDrawn    = (SysStatus)-1;
  drawnToken   = "";
  drawnPending = -1;
  drawnLink    = ' ';
}

// ================================================================
// ACTIONS
// ================================================================

void sendNextCall() {

  checkSystemStatus();
  if (sysStatus != SYS_OK) { refreshDisplay(); return; }

  if (pendingCount <= 0) {
    lcdStatusMessage("TOKEN", "END");
    delay(1500);
    lastDrawn = (SysStatus)-1;
    refreshDisplay();
    return;
  }

  String body = "{\"device_name\":\"" + DEVICE_NAME + "\"}";
  String response = httpPost("/api/nextCall", body);

  if (response.length() == 0) {
    sysStatus = SYS_NO_SERVER;
    lastDrawn = (SysStatus)-1;
    refreshDisplay();
    return;
  }

  String token = extractToken(response);
  if (token.length() > 0) lastToken = token;

  handleResponse();
}

void sendCallToken(String tokenNo) {
  String body = "{\"device_name\":\"" + DEVICE_NAME + "\",\"token\":" + tokenNo + "}";
  String response = httpPost("/api/randomCall", body);

  if (response.length() == 0) {
    sysStatus = SYS_NO_SERVER;
    lastDrawn = (SysStatus)-1;
    refreshDisplay();
    return;
  }

  String token = extractToken(response);
  if (token.length() > 0) lastToken = token;

  handleResponse();
}

void sendRepeat() {
  String body = "{\"device_name\":\"" + DEVICE_NAME + "\"}";
  String response = httpPost("/api/repeatCall", body);

  if (response.length() == 0) {
    sysStatus = SYS_NO_SERVER;
    lastDrawn = (SysStatus)-1;
    refreshDisplay();
    return;
  }

  String token = extractToken(response);
  if (token.length() > 0) lastToken = token;

  handleResponse();
}

void sendTvRefresh() {
  lcdStatusMessage("TV", "REFRESH");
  lastDrawn = (SysStatus)-1;

  String body = "{\"device_name\":\"" + DEVICE_NAME + "\"}";
  String response = httpPost("/api/tvRefresh", body);

  delay(1000);

  checkSystemStatus();
  refreshDisplay();
}

void handleResponse() {
  checkSystemStatus();
  lastDrawn = (SysStatus)-1;
  refreshDisplay();
}

// ================================================================
// HTTP
// ================================================================

String httpPost(String path, String body) {
  EthernetClient client;
  String result = "";

  if (Ethernet.linkStatus() == LinkOFF) {
    sysStatus = SYS_NO_LINK;
    return "";
  }

  if (!client.connect(server, SERVER_PORT)) {
    return "";                     // caller decides what this means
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
    if (!client.connected()) {     // server closed on us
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

String httpGet(String path) {
  EthernetClient client;
  String result = "";

  if (Ethernet.linkStatus() == LinkOFF) {
    sysStatus = SYS_NO_LINK;
    return "";
  }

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
    if (!client.connected()) {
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

// ================================================================
// KEYPAD
// ================================================================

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