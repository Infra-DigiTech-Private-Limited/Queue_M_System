#include <ESP8266WiFi.h>

#define START_BYTE '('
#define END_BYTE ')'
#define NEXT_X 2

const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

const char* mainServerIP = "192.168.0.200";
const char* parallelServerIP = "192.168.0.201";
const int serverPort = 80;

#define MAIN_TIMEOUT_MS      2000
#define PARALLEL_TIMEOUT_MS  800    // a dead parallel display must not slow the main one
#define PARALLEL_RETRY_MS    5000

WiFiClient espClient;

int messageFlag = 0;
unsigned long lastSendTime = 0;
String message = "";
String outgoingMessage = "EMPTYC\n";
char connectionState = 'D';
bool connectFlag = false;

// Returns the previous/called token for the selected caller from a PEND response.
// Expected format: PENDC<pending>|<previous>,...
int getPreviousTokenForCaller(const String& incomingRaw, int callerNumber) {
  String incoming = incomingRaw;
  incoming.trim();

  if (!incoming.startsWith("PEND") || incoming.length() < 6) {
    return -1;
  }

  String payload = incoming.substring(5); // remove PEND + connection state
  int currentCaller = 1;
  int start = 0;

  while (start < payload.length()) {
    int comma = payload.indexOf(',', start);
    String element = (comma == -1) ? payload.substring(start)
                                   : payload.substring(start, comma);

    if (currentCaller == callerNumber) {
      int separator = element.indexOf('|');
      if (separator == -1) return -1;
      return element.substring(separator + 1).toInt();
    }

    if (comma == -1) break;
    start = comma + 1;
    currentCaller++;
  }

  return -1;
}

void processIncomingMessage(String incoming) {
  int elementIndex = NEXT_X - 1;
  String elements[30];
  int count = 0;

  incoming.trim();
  if (!incoming.startsWith("PEND") || incoming.length() < 6) return;

  connectionState = incoming.charAt(4);
  incoming = incoming.substring(5);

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
      Serial.print(String("P") + connectionState + pending + " " + previous);
      Serial.print(END_BYTE);
    }
  }
}

// Sends one command and optionally returns the receiver response.
bool sendToDisplay(const char* displayIP, const String& data,
                   bool processResponse, String* response = nullptr,
                   uint32_t timeoutMs = MAIN_TIMEOUT_MS) {
  espClient.setTimeout(timeoutMs);

  if (!espClient.connect(displayIP, serverPort)) {
    espClient.stop();
    return false;
  }

  espClient.setNoDelay(true);
  espClient.print(data);
  String incoming = espClient.readStringUntil('\n');
  espClient.stop();

  if (response != nullptr) {
    *response = incoming;
  }

  if (processResponse && incoming.length() > 0) {
    processIncomingMessage(incoming);
  }

  return true;
}

// Parallel display: short timeout and back-off when it is offline.
bool sendToParallel(const String& data) {
  static uint32_t retryAt = 0;
  if ((int32_t)(millis() - retryAt) < 0) return false;
  bool ok = sendToDisplay(parallelServerIP, data, false, nullptr, PARALLEL_TIMEOUT_MS);
  if (!ok) retryAt = millis() + PARALLEL_RETRY_MS;
  return ok;
}

void reportMainConnection(bool mainConnected) {
  if (mainConnected) {
    connectFlag = true;
    Serial.print(START_BYTE);
    Serial.print("CONT       ");
    Serial.print(END_BYTE);
  } else {
    connectFlag = false;
    Serial.print(START_BYTE);
    Serial.print("DISC       ");
    Serial.print(END_BYTE);
  }
}

void sendToServer() {
  String messageToSend = outgoingMessage;
  String mainResponse = "";

  // NEXT must be executed only by the main receiver. The selected token is
  // then mirrored explicitly to the parallel receiver, preventing each unit
  // from independently advancing its queue.
  if (messageToSend.startsWith("NEXT")) {
    bool mainConnected = sendToDisplay(mainServerIP, messageToSend, true, &mainResponse);
    reportMainConnection(mainConnected);

    if (mainConnected) {
      int selectedToken = getPreviousTokenForCaller(mainResponse, NEXT_X);
      if (selectedToken > 0) {
        String mirrorCommand = "AN" + String(selectedToken) + "|" + String(NEXT_X) + "\n";
        sendToParallel(mirrorCommand);
      } else {
        // No pending token: only refresh parallel status without advancing it.
        sendToParallel("EMPTYC\n");
      }
    }
  } else {
    // Random call, Repeat and status commands are safe to send identically.
    bool mainConnected = sendToDisplay(mainServerIP, messageToSend, true);
    reportMainConnection(mainConnected);
    sendToParallel(messageToSend);
  }

  outgoingMessage = "EMPTYC\n";
  lastSendTime = millis();
}

void setup_wifi() {
  delay(10);
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(START_BYTE);
    Serial.print("DISC       ");
    Serial.print(END_BYTE);
  }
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

void processMessage() {
  message.trim();

  if (message == "****") {
    outgoingMessage = "NEXT" + String(NEXT_X) + "\n";
  } else if (message == "####") {
    outgoingMessage = "REP" + String(NEXT_X) + "\n";
  } else if (message.length() < 4) {
    outgoingMessage = "AN" + message + "|" + String(NEXT_X) + "\n";
  } else {
    outgoingMessage = "EMPTY\n";
  }

  message = "";
  sendToServer();
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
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
      message = "";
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
