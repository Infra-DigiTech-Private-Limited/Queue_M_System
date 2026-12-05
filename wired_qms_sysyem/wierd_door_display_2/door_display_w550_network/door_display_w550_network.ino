#include <SPI.h>
#include <Ethernet.h>
#include <EthernetClient.h>

byte mac[] = { 0xDE, 0xAD, 0xBE, 0xEF, 0xDD, 0x01 };

IPAddress ip(192, 168, 0, 220);
IPAddress gateway(192, 168, 0, 1);
IPAddress subnet(255, 255, 255, 0);
IPAddress dns(192, 168, 0, 1);

IPAddress server(192, 168, 0, 180);
const int SERVER_PORT = 8001;

#define W5500_CS 10
#define W5500_RST 5

const String DEVICE_NAME = "cu1";

String lastToken = "00";

unsigned long lastUpdate = 0;
const unsigned long UPDATE_INTERVAL = 2000;

String extractToken(String response) {
  int devPos = response.indexOf("\"device_name\":\"" + DEVICE_NAME + "\"");
  if (devPos < 0) return "";

  int tokenPos = response.indexOf("\"previous_token\":", devPos);
  if (tokenPos < 0) return "";

  tokenPos += 17;

  int endPos = response.indexOf(",", tokenPos);
  if (endPos < 0) endPos = response.indexOf("}", tokenPos);

  String token = response.substring(tokenPos, endPos);
  token.trim();

  if (token == "0" || token == "null" || token.length() == 0) return "00";

  return token;
}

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
  return result;
}

void sendToDisplay(String token) {
  Serial.println(token);   // Network UNO TX/D1 -> Display UNO RX/D0
}

void updateToken() {
  String response = httpGet("/calling_units");

  if (response.length() > 0) {
    String token = extractToken(response);

    if (token.length() > 0 && token != lastToken) {
      lastToken = token;
      sendToDisplay(lastToken);
    }
  }
}

void setup() {
  Serial.begin(9600);

  pinMode(W5500_RST, OUTPUT);
  digitalWrite(W5500_RST, LOW);
  delay(200);
  digitalWrite(W5500_RST, HIGH);
  delay(500);

  Ethernet.init(W5500_CS);
  Ethernet.begin(mac, ip, dns, gateway, subnet);
  delay(2000);

  sendToDisplay("00");
  updateToken();
}

void loop() {
  if (millis() - lastUpdate > UPDATE_INTERVAL) {
    lastUpdate = millis();
    updateToken();
  }
}