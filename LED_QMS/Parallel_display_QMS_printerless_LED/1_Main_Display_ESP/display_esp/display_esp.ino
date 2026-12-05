#include <Arduino.h>
#include <TimeLib.h>   // Paul Stoffregen Time library
#include <ESP8266WiFi.h> // ESP default Wifi library
#include <EEPROM.h>

// Staging Area for defenitions and macros

#define DEBUG 0   // 1 = enable, 0 = disable

#if DEBUG

  #define DEBUG_PRINT(...)    \
    Serial.print("[debug]\t"); \
    Serial.print(__VA_ARGS__)

  #define DEBUG_PRINTLN(...)  \
    Serial.print("[debug]\t"); \
    Serial.println(__VA_ARGS__)

#else

  #define DEBUG_PRINT(...)
  #define DEBUG_PRINTLN(...)

#endif

// 1 = token printer present (tokens issued by printer buttons)
// 0 = NO printer: tokens START..END (set in the app) are all pending and are
//     called serially with NEXT; random call / repeat work as usual.
#define USE_PRINTER 0

#define WIFI_SSID     "YOUR_WIFI_SSID"
#define WIFI_PASS     "YOUR_WIFI_PASSWORD"

#define TCP_PORT 80

// Static IP configuration
#define WIFI_IP       IPAddress(192, 168, 0, 200)
#define WIFI_GATEWAY  IPAddress(192, 168, 0, 1)
#define WIFI_SUBNET   IPAddress(255, 255, 255, 0)
#define WIFI_DNS      IPAddress(8, 8, 8, 8)

#define PRINTER_IP    IPAddress(192, 168, 0, 100)
#define PRINTER_PORT  9100

#define PRINTER_TIMEOUT_MS  3000
#define PRINTER_DISCONNECT_COUNT 3

// Parallel display (no printer attached). Main pushes issued-token state to it.
#define PARALLEL_ENABLED         1
#define PARALLEL_IP              IPAddress(192, 168, 0, 201)
#define PARALLEL_PORT            80
#define PARALLEL_TIMEOUT_MS      500
#define PARALLEL_RETRY_MS        5000

#define HEARTBEAT_BYTES  \
  { 0x1F, 0x1B, 0x1F, 0x84, 0x10, 0x0D, \
    0x1F, 0x1B, 0x1F, 0x84, 0x10, 0x09, \
    0x02, 0x05 }

#define MAX_INTERVAL_TASKS  10
#define MAX_TIME_TASKS      10

#define CMD_START_CHAR  'Z'
#define CMD_END_CHAR    'Y'

#define MAX_QUEUES   4
#define MAX_CALLERS  9


#define EEPROM_SIZE   2048
#define EEPROM_MAGIC  0xA55A1234


// Macros end here

// scheduler code here

typedef void (*TaskFn)();

struct IntervalTask {
  TaskFn fn;
  uint32_t intervalMs;
  uint32_t lastRun;
};

struct TimeTask {
  TaskFn fn;
  time_t triggerTime;
  bool executed;
};

IntervalTask intervalTasks[MAX_INTERVAL_TASKS];
TimeTask timeTasks[MAX_TIME_TASKS];

uint8_t intervalTaskCount = 0;
uint8_t timeTaskCount = 0;

bool scheduleEvery(uint32_t intervalMs, TaskFn fn);
bool scheduleAt(time_t when, TaskFn fn);
void schedulerLoop();
void setSystemTime(
  int yr, int mon, int day,
  int hr, int min, int sec
);
static String twoDigits(int v);
String getTimeString();
bool setTimeFromString(const String &s);

// end of scheduler code

// additional function declrations and global variables
typedef void (*CommandCallback)(const String &payload);

void connectWifi();
void heartbeat();
void syncParallel();
void initCommandProcessor();

void startTcpServer();
void tcpServerTick();

void handleSetQueue(const String &cmd, Stream &out);
void handleSetCaller(const String &cmd, Stream &out);
void handleGetAll(Stream &out);
void handleGetCtr(Stream &out);

int tokens[] = {0,0,0,0};
bool parallelDirty[4] = {false,false,false,false};
uint32_t parallelNextTry = 0;
bool initFlag = false;

WiFiServer tcpServer(TCP_PORT);

struct CommandEntry {
  const char *cmd;
  CommandCallback cb;
};

struct Queue {
  int start;
  int end;
  int current;
  int called;
  int cycle;
  char serviceName[30];   // FIXED
};

struct Caller {
  int CounterNumber;
  int previous;
  uint8_t queues[4];   // index-only reference to queues
};

struct PersistentData {
  uint32_t magic;
  Queue queues[MAX_QUEUES];
  Caller callers[MAX_CALLERS];
  uint8_t copies;
  char line1[30];
  char line2[30];
  int prevDate;
};

PersistentData data;


static String cmdBuffer;
static bool receiving = false;

int disconnectCount = 0;

void dispatchCommand(const String &cmd);

// commands
void cmdPing(const String &payload);
void cmdStatus(const String &payload);
void cmdSetTime(const String &payload);
void cmdGetCtr(const String &payload);

void processSerialCommands();

void loadDefaults();
void loadFromEEPROM();
void saveToEEPROM();
void initQueuesAndCallers();

// tokens logic
int issue(int queueIndex);
int pending(int queueIndex);
void resetSystem();
void factoryReset();
int callNext(int callerIndex);
int pendingCaller(int callerIndex);
void processCommand(const String &cmd, Stream &out);
void syncTime();
String getPendingString();
bool initalReset = false;

void sendLarge(Stream &out);
void sendMedium(Stream &out);
void sendTall(Stream &out);
void sendWide(Stream &out);
void sendCenter(Stream &out);
void sendCut(Stream &out);
void sendSmall(Stream &out);
void sendReset(Stream &out);
void sendNewLine(Stream &out);

void printLine1(Stream &out);
void printLine2(Stream &out);
void printDateTime(Stream &out);
void printToken(int token, Stream &out);
void printServiceLine(int index, Stream &out);
void smallGap(Stream &out);
void bigGap(Stream &out);
String to12HourFormat(const String &time24);


CommandEntry commands[] = {
  { "PING",    cmdPing },
  { "STATUS",  cmdStatus },
  { "DATE", cmdSetTime },
  { "CTR", cmdGetCtr },
};

#define COMMAND_COUNT 4

// end of additional function declrations

void setup() {
  delay(7000);
  // put your setup code here, to run once:
  Serial.begin(9600);
  DEBUG_PRINTLN("Program has started");
  initQueuesAndCallers();
#if USE_PRINTER
  scheduleEvery(1000,heartbeat);
#endif
  scheduleEvery(60000,syncTime);
#if USE_PRINTER && PARALLEL_ENABLED
  scheduleEvery(1000,syncParallel);
#endif
  startTcpServer();
}

void loop() {
  // put your main code here, to run repeatedly:
  connectWifi();
  processSerialCommands();
  tcpServerTick();
  schedulerLoop();
}



// additional function defenitions
bool scheduleEvery(uint32_t intervalMs, TaskFn fn) {
  if (intervalTaskCount >= MAX_INTERVAL_TASKS) return false;

  intervalTasks[intervalTaskCount++] = {
    fn,
    intervalMs,
    millis()
  };
  return true;
}

bool scheduleAt(time_t when, TaskFn fn) {
  if (timeTaskCount >= MAX_TIME_TASKS) return false;

  timeTasks[timeTaskCount++] = {
    fn,
    when,
    false
  };
  return true;
}

void schedulerLoop() {
  uint32_t nowMs = millis();
  time_t nowTime = now();

  // Interval tasks
  for (uint8_t i = 0; i < intervalTaskCount; i++) {
    if (nowMs - intervalTasks[i].lastRun >= intervalTasks[i].intervalMs) {
      intervalTasks[i].lastRun = nowMs;
      intervalTasks[i].fn();
    }
  }

  // Time-based tasks
  for (uint8_t i = 0; i < timeTaskCount; i++) {
    if (!timeTasks[i].executed && nowTime >= timeTasks[i].triggerTime) {
      timeTasks[i].executed = true;
      timeTasks[i].fn();
    }
  }
}

void setSystemTime(
  int yr, int mon, int day,
  int hr, int min, int sec
) {
  setTime(hr, min, sec, day, mon, yr);
}

time_t getSystemTime() {
  return now();
}

static String twoDigits(int v) {
  if (v < 10) return "0" + String(v);
  return String(v);
}

String getTimeString() {
  time_t t = now();

  String s;
  s.reserve(20);   // avoid reallocations

  s += twoDigits(day(t));
  s += "/";
  s += twoDigits(month(t));
  s += "/";
  s += String(year(t));
  s += "T";
  s += twoDigits(hour(t));
  s += ":";
  s += twoDigits(minute(t));
  s += ":";
  s += twoDigits(second(t));

  return s;
}

bool setTimeFromString(const String &s) {
  // Strict length check: DD-MM-YYYYTHH:MM:SS
  if (s.length() != 19) return false;

  // Validate fixed separators
  if (s[2]  != '/' ||
      s[5]  != '/' ||
      s[10] != 'T' ||
      s[13] != ':' ||
      s[16] != ':')
    return false;

  int dd   = s.substring(0, 2).toInt();
  int mm   = s.substring(3, 5).toInt();
  int yyyy = s.substring(6, 10).toInt();
  int hh   = s.substring(11, 13).toInt();
  int min  = s.substring(14, 16).toInt();
  int ss   = s.substring(17, 19).toInt();

  // Sanity checks
  if (dd < 1 || dd > 31) return false;
  if (mm < 1 || mm > 12) return false;
  if (hh < 0 || hh > 23) return false;
  if (min < 0 || min > 59) return false;
  if (ss < 0 || ss > 59) return false;

  setTime(hh, min, ss, dd, mm, yyyy);
  if(!initalReset){
    if(data.prevDate!=dd){
      data.prevDate=dd;
      saveToEEPROM();
      resetSystem();
    }
    initalReset = true;
  }
  return true;
}


void heartbeat() {
  WiFiClient client;
  uint32_t start;

  DEBUG_PRINTLN("Heartbeat: starting");

  // Ensure WiFi is connected
  if (WiFi.status() != WL_CONNECTED) {
    DEBUG_PRINTLN("Heartbeat error: WiFi not connected");
    return;
  }

  // Attempt connection
  DEBUG_PRINTLN("Heartbeat: connecting to server");
  client.setTimeout(1000);
  if (!client.connect(PRINTER_IP, PRINTER_PORT)) {
    DEBUG_PRINTLN("Heartbeat error: connection failed");
    client.stop();
    disconnectCount++;
    return;
  }

  DEBUG_PRINTLN("Heartbeat: connected");

  // Send heartbeat payload
  String payload = "HEARTBEAT\n";
  uint8_t hb[] = HEARTBEAT_BYTES;

  if (client.write(hb, sizeof(hb)) == 0) {
    DEBUG_PRINTLN("Heartbeat error: send failed");
    client.stop();
    return;
  }

  DEBUG_PRINTLN("Heartbeat: payload sent");

  // Wait for response with timeout
  start = millis();
  while (!client.available()) {
    if (millis() - start > PRINTER_TIMEOUT_MS) {
      DEBUG_PRINTLN("Heartbeat error: response timeout");
      disconnectCount++;
      client.stop();
      return;
    }
    delay(10); // feed watchdog
  }
  
  DEBUG_PRINTLN("Heartbeat: response received");

  uint8_t rb[20] = {};
  int i = 0;
  // Read all available data
  while (client.available()) {
    rb[i] = client.read();
    i++;
  }
  DEBUG_PRINTLN(String("Response length: ")+i);
  if(i==13){
    int newTokens[] = {rb[5]*256+rb[6],rb[7]*256+rb[8],rb[9]*256+rb[10],rb[11]*256+rb[12]};
    if(!initFlag){
      for(int j=0;j<4;j++){
        tokens[j] = newTokens[j];
      }
      initFlag = true;
    }
    else{
      for(int j=0;j<4;j++){
        if(tokens[j] != newTokens[j]){
          DEBUG_PRINTLN(String("button press ")+j);
          tokens[j] = newTokens[j];
          int tokenNumber = issue(j);
          parallelDirty[j] = true;
          DEBUG_PRINTLN("Token issued: ");
          DEBUG_PRINTLN(tokenNumber);
          for(int x=0;x<data.copies;x++){
            printLine1(client);
            printLine2(client);
            printDateTime(client);
            printToken(tokenNumber,client);
            printServiceLine(j,client);
            sendNewLine(client);
            sendNewLine(client);
            sendNewLine(client);
            sendNewLine(client);
            sendNewLine(client);
            sendNewLine(client);
            sendCut(client);
          }
          saveToEEPROM();
        }
      }
    }
  }
  disconnectCount = 0;
  // Disconnect
  client.stop();
  DEBUG_PRINTLN("Heartbeat: disconnected");
}

// Pushes the latest issued-token state of any changed queue to the parallel
// display. State based (current + cycle), so a retry is always safe/idempotent.
void syncParallel() {
  if (WiFi.status() != WL_CONNECTED) return;
  if ((int32_t)(millis() - parallelNextTry) < 0) return;

  for (int q = 0; q < MAX_QUEUES; q++) {
    if (!parallelDirty[q]) continue;

    WiFiClient pc;
    pc.setTimeout(PARALLEL_TIMEOUT_MS);
    if (!pc.connect(PARALLEL_IP, PARALLEL_PORT)) {
      pc.stop();
      parallelNextTry = millis() + PARALLEL_RETRY_MS;   // back off, stay dirty
      DEBUG_PRINTLN("Parallel: connect failed");
      return;
    }

    pc.print(String("SYNCQ|") + q + "|" + data.queues[q].current + "|" + data.queues[q].cycle + "\n");
    String resp = pc.readStringUntil('\n');
    pc.stop();
    resp.trim();

    if (resp == "OK") {
      parallelDirty[q] = false;
    } else {
      parallelNextTry = millis() + PARALLEL_RETRY_MS;
      DEBUG_PRINTLN("Parallel: bad response");
      return;
    }
  }
}

void sendLarge(Stream &out){
  out.write(29);
  out.write(33);
  out.write(0x44);
}

void sendMedium(Stream &out){
  out.write(29);
  out.write(33);
  out.write(0x11);
}

void sendTall(Stream &out){
  out.write(29);
  out.write(33);
  out.write(0x01);
}

void sendWide(Stream &out){
  out.write(29);
  out.write(33);
  out.write(0x10);
}

void sendCenter(Stream &out){
  out.write(27);
  out.write(97);
  out.write(1);
}

void sendCut(Stream &out){
  out.write(0x1b);
  out.write(0x6d);
}

void sendSmall(Stream &out){
  out.write(29);
  out.write(33);
  out.write(0x0);
}

void sendReset(Stream &out){
  out.write(27);
  out.write(64);
}

void sendNewLine(Stream &out){
  out.write(0x1b);
  out.write(0x64);
  out.write(0x01);
}

void printLine1(Stream &out){
  //title
  sendReset(out);
  sendCenter(out);
  sendMedium(out);
  for(int k=0;data.line1[k]!=0;k++){
    out.write(data.line1[k]);
  }
  out.write('\n');
}

void printLine2(Stream &out){
  sendReset(out);
  sendCenter(out);
  sendMedium(out);
  for(int k=0;data.line2[k]!=0;k++){
    out.write(data.line2[k]);
  }
  out.write('\n');
}

void smallGap(Stream &out){
  sendReset(out);
  out.println("");
}

void bigGap(Stream &out){
  sendReset(out);
  sendMedium(out);
  out.println("");
}

String to12HourFormat(const String &time24) {
  // Expecting "HH:MM:SS"
  int hh = time24.substring(0, 2).toInt();
  String mm = time24.substring(3, 5);

  bool isPM = (hh >= 12);
  int hh12 = hh % 12;
  if (hh12 == 0) hh12 = 12;

  String result;
  if (hh12 < 10) result += "0";
  result += String(hh12);
  result += ":";
  result += mm;
  result += isPM ? " PM" : " AM";

  return result;
}


void printDateTime(Stream &out){
  smallGap(out);
  sendReset(out);
  String dateTime = getTimeString();
  int splitIndex = dateTime.indexOf('T');
  String outString = dateTime.substring(0,splitIndex) +"            "+ to12HourFormat(dateTime.substring(splitIndex+1));
  sendCenter(out);
  sendTall(out);
  out.println(" Date                 Time");
  out.println(outString);
}

void printToken(int token, Stream &out){
  sendReset(out);
  sendCenter(out);
  sendMedium(out);
  out.println("TOKEN");
  sendLarge(out);
  String tkn="";
  if(token<10){
    tkn+="00";
  }
  else if(token<100){
    tkn+="0";
  }
  tkn+=token;
  out.println(tkn);
}

void printServiceLine(int index,Stream &out){
  sendReset(out);
  sendCenter(out);
  sendMedium(out);
  for(int k=0;data.queues[index].serviceName[k]!=0;k++){
    out.write(data.queues[index].serviceName[k]);
  }
  out.write('\n');
}

void connectWifi() {
  // If already connected, do nothing
  if (WiFi.status() == WL_CONNECTED) {
    return;
  }

  DEBUG_PRINTLN("WiFi disconnected, connecting...");

  WiFi.mode(WIFI_STA);
  WiFi.disconnect(true);
  delay(100);

  if (!WiFi.config(WIFI_IP, WIFI_GATEWAY, WIFI_SUBNET, WIFI_DNS)) {
    DEBUG_PRINTLN("Static IP config failed");
  }

  WiFi.begin(WIFI_SSID, WIFI_PASS);

  // BLOCK until connected
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);              // allow WiFi background tasks
    DEBUG_PRINTLN("Waiting for WiFi...");
  }

  DEBUG_PRINTLN("WiFi connected");
  DEBUG_PRINTLN(WiFi.localIP().toString());
  syncTime();
}

void initCommandProcessor() {
  cmdBuffer.reserve(64);
}

void dispatchCommand(const String &cmd) {
  for (size_t i = 0; i < COMMAND_COUNT; i++) {
    if (cmd.startsWith(commands[i].cmd)) {
      String payload = cmd.substring(String(commands[i].cmd).length());
      payload.trim();
      commands[i].cb(payload);
      return;
    }
  }

  DEBUG_PRINTLN("CMD: Unknown command");
}

void cmdPing(const String &payload) {
  DEBUG_PRINTLN("CMD: PING");
}

void cmdStatus(const String &payload) {
  DEBUG_PRINTLN("CMD: STATUS");
}

void cmdSetTime(const String &payload) {
  DEBUG_PRINTLN("CMD: SETTIME");
  DEBUG_PRINTLN(payload);
  setTimeFromString(payload);   // your earlier function
}

void cmdGetCtr(const String &payload){
  DEBUG_PRINTLN("CMD: CTR");
  DEBUG_PRINTLN(payload);
  Serial.print(CMD_START_CHAR);
  for(int i=0;i<3;i++){
    Serial.print(data.callers[i].CounterNumber);
    if(i<2){
      Serial.print(",");
    }
  }
  Serial.println(CMD_END_CHAR);
}
void processSerialCommands() {
  while (Serial.available()) {
    char c = Serial.read();

    if (!receiving) {
      if (c == CMD_START_CHAR) {
        receiving = true;
        cmdBuffer = "";
      }
    } else {
      if (c == CMD_END_CHAR) {
        receiving = false;
        dispatchCommand(cmdBuffer);
      } else {
        // Optional: guard against overflow
        if (cmdBuffer.length() < 128) {
          cmdBuffer += c;
        } else {
          // overflow → reset
          receiving = false;
          cmdBuffer = "";
          DEBUG_PRINTLN("CMD buffer overflow");
        }
      }
    }
  }
}

void loadDefaults() {
  DEBUG_PRINTLN("EEPROM empty, loading defaults");

  // Queues
  for (int i = 0; i < MAX_QUEUES; i++) {
    data.queues[i].start       = 0;
    data.queues[i].end         = 100;
    data.queues[i].current     = 0;
    data.queues[i].called      = 0;
    data.queues[i].cycle       = 0;
    for(int j=0; j<30;j++){
      data.queues[i].serviceName[j] = 0;
    }
  }
  DEBUG_PRINTLN("Queues loaded");
  // Callers
  for (int i = 0; i < MAX_CALLERS; i++) {
    data.callers[i].previous = 0;
    data.callers[i].CounterNumber = i+1;
    for (int q = 0; q < MAX_QUEUES; q++) {
      data.callers[i].queues[q] = 4;  // default mapping
    }
  }
  DEBUG_PRINTLN("Callers loaded");
  for(int j=0; j<30;j++){
    data.line1[j] = 0;
    data.line2[j] = 0;
  }
  DEBUG_PRINTLN("line1&2 loaded");
  data.magic = EEPROM_MAGIC;
  DEBUG_PRINTLN("magic loaded");
  data.prevDate = 0;
  DEBUG_PRINTLN("date loaded");
  data.copies = 1;
  DEBUG_PRINTLN("copies loaded");
}

void loadFromEEPROM() {
  EEPROM.get(0, data);

  if (data.magic != EEPROM_MAGIC) {
    loadDefaults();
    DEBUG_PRINTLN("loading done, saving");
    saveToEEPROM();
    DEBUG_PRINTLN("Saved to EEPROM");
  } else {
    DEBUG_PRINTLN("EEPROM data loaded");
  }
}

void saveToEEPROM() {
  EEPROM.put(0, data);
  EEPROM.commit();
  DEBUG_PRINTLN("EEPROM data saved");
}

void initQueuesAndCallers() {
  EEPROM.begin(EEPROM_SIZE);
  loadFromEEPROM();
}

int issue(int queueIndex) {
  DEBUG_PRINTLN("issue: function call: ");
  DEBUG_PRINTLN(queueIndex);
  if (queueIndex < 0 || queueIndex >= MAX_QUEUES) {
    DEBUG_PRINTLN("issue: invalid queue index");
    return 0;
  }

  Queue &q = data.queues[queueIndex];

  // Issue current token
  

  q.current++;

  // Optional: clamp to end
  if (q.current > q.end) {
    q.current = q.start+1;
    q.cycle++;
  }
  int tokenNumber = q.current;
  DEBUG_PRINTLN("issue: token issued ");
  DEBUG_PRINTLN(tokenNumber);
  saveToEEPROM();
  return tokenNumber;
}

int pending(int queueIndex) {
  if (queueIndex < 0 || queueIndex >= MAX_QUEUES) {
    DEBUG_PRINTLN("Pending: invalid queue index");
    return 0;
  }

  Queue &q = data.queues[queueIndex];

  int p = (q.current - q.called) + (q.cycle*(q.end-q.start));
  if (p < 0) p = 0;

  return p;
}

void resetSystem() {
  DEBUG_PRINTLN("Reset: resetting runtime state");

  // Reset callers
  for (int i = 0; i < MAX_CALLERS; i++) {
    data.callers[i].previous = 0;
  }

  // Reset queues
  for (int i = 0; i < MAX_QUEUES; i++) {
#if USE_PRINTER
    data.queues[i].called  = data.queues[i].start;
    data.queues[i].current = data.queues[i].start;
#else
    // No printer: every token from START to END is pending from the start and
    // is called serially (START is the first token, END the last).
    int first = (data.queues[i].start < 1) ? 1 : data.queues[i].start;
    data.queues[i].called  = first - 1;
    data.queues[i].current = (data.queues[i].end < first) ? (first - 1) : data.queues[i].end;
#endif
    data.queues[i].cycle = 0;
  }
  saveToEEPROM();
  DEBUG_PRINTLN("Reset: done");
}

void factoryReset() {
  DEBUG_PRINTLN("Factory reset: loading defaults");

  loadDefaults();
  saveToEEPROM();

  DEBUG_PRINTLN("Factory reset: EEPROM updated");
}

int callNext(int callerIndex) {
  if (callerIndex < 0 || callerIndex >= MAX_CALLERS)
    return -1;

  Caller &c = data.callers[callerIndex];

  for (int i = 0; i < MAX_QUEUES; i++) {
    int qIndex = c.queues[i];

    // Stop if queue index is invalid
    if (qIndex < 0 || qIndex >= MAX_QUEUES)
      break;

    if (pending(qIndex) > 0) {
      Queue &q = data.queues[qIndex];
      q.called++;
      if(q.called>q.end && q.cycle>0){
        q.cycle--;
        q.called = q.start+1;
      }
      int token = q.called;
      c.previous = token;
      saveToEEPROM();
      return token;
    }
  }
  return -1; // nothing pending
}

int pendingCaller(int callerIndex) {
  int totalPending = 0;

  // safety check
  if (callerIndex < 0 || callerIndex >= MAX_CALLERS) {
    return 0;
  }

  for (int i = 0; i < 4; i++) {
    int qIndex = data.callers[callerIndex].queues[i];

    // break if queue index is out of valid range
    if (qIndex < 0 || qIndex >= MAX_QUEUES) {
      break;
    }

    totalPending += pending(qIndex);
  }

  return totalPending;
}

void startTcpServer() {
  tcpServer.begin();
  tcpServer.setNoDelay(true);
  DEBUG_PRINTLN("TCP server started");
}

void tcpServerTick() {
  static WiFiClient Rclient;
  static unsigned long lastRxTime = 0;
  // DEBUG_PRINTLN("tcp server tick");
  // Accept client if none or disconnected
  if (!Rclient || !Rclient.connected()) {
    Rclient = tcpServer.accept();
    if (Rclient) {
      DEBUG_PRINTLN("TCP client connected");
      lastRxTime = millis();
    }
    return;
  }

  // Process incoming data
  if (Rclient.available()) {
    lastRxTime = millis();

    String cmd = Rclient.readStringUntil('\n');
    cmd.trim();

    if (cmd.length()) {
      DEBUG_PRINTLN("TCP CMD: " + cmd);
      processCommand(cmd, Rclient);
    }
  }

  // Timeout handling
  if (millis() - lastRxTime > PRINTER_TIMEOUT_MS) {
    DEBUG_PRINTLN("TCP client timeout");
    Rclient.stop();
  }
}

void processCommand(const String &cmd, Stream &out) {
  // Example
  if (cmd.startsWith("AN000")) {
    resetSystem();
    out.print(getPendingString()+"\n");
    Serial.print(CMD_START_CHAR);
    Serial.print("RESET");
    Serial.println(CMD_END_CHAR);
  }
  else if (cmd.startsWith("GETALL")) {
    handleGetAll(out);
  }
  else if (cmd.startsWith("SETQ|")) {
    handleSetQueue(cmd, out);
    resetSystem();
  }

  else if (cmd.startsWith("SETC|")) {
    handleSetCaller(cmd, out);
    resetSystem();
  }

  else if (cmd.startsWith("SETCP|")) {
    DEBUG_PRINTLN("setting copies");
    int val = cmd.substring(6).toInt();
    DEBUG_PRINTLN(val);
    data.copies = val;
    saveToEEPROM();
    resetSystem();
    out.println("OK");
  }

  else if (cmd.startsWith("SETLINE1|")) {
    String val = cmd.substring(9);
    for(int j=0; j<30;j++){
      data.line1[j] = 0;
    }
    for(int j=0;j<val.length();j++){
      data.line1[j] = val.charAt(j);
    }
    resetSystem();
    out.println("OK");
  }

  else if (cmd.startsWith("SETLINE2|")) {
    String val = cmd.substring(9);
    for(int j=0; j<30;j++){
      data.line2[j] = 0;
    }
    for(int j=0;j<val.length();j++){
      data.line2[j] = val.charAt(j);
    }
    resetSystem();
    out.println("OK");
  }
  
  else if(cmd.startsWith("AN")){
    int counter = cmd.substring(cmd.indexOf("|")+1).toInt();
    int token = cmd.substring(2,cmd.indexOf("|")).toInt();
    DEBUG_PRINTLN(cmd);
    DEBUG_PRINTLN(counter);
    DEBUG_PRINTLN(token);
    if(token==0){
      return;
    }
    data.callers[counter-1].previous = token;
    saveToEEPROM();
    Serial.print(CMD_START_CHAR);
    Serial.print("AN");
    Serial.print(token);
    Serial.print("|");
    Serial.print(data.callers[counter-1].CounterNumber);
    Serial.print(CMD_END_CHAR);
    out.print(getPendingString()+"\n");
  }
  else if (cmd.startsWith("EMPTYC")) {
    out.print(getPendingString()+"\n");
  }
  else if (cmd.startsWith("FRESET")) {
    factoryReset();
    resetSystem();
    out.print("OK\n");
    Serial.print(CMD_START_CHAR);
    Serial.print("RESET");
    Serial.println(CMD_END_CHAR);
  }
  else if(cmd.startsWith("NEXT")){
    int callerIndex = cmd.substring(4).toInt()-1;
    int token = callNext(callerIndex);
    Serial.print(CMD_START_CHAR);
    Serial.print("AN");
    Serial.print(token);
    Serial.print("|");
    Serial.print(data.callers[callerIndex].CounterNumber);
    Serial.println(CMD_END_CHAR);
    out.print(getPendingString()+"\n");
  }
  else if(cmd.startsWith("REP")){
    int callerIndex = cmd.substring(3).toInt()-1;
    out.print(getPendingString()+"\n");
    Serial.print(CMD_START_CHAR);
    Serial.print("AN");
    Serial.print(data.callers[callerIndex].previous);
    Serial.print("|");
    Serial.print(data.callers[callerIndex].CounterNumber);
    Serial.println(CMD_END_CHAR);
  }
  else if(cmd.startsWith("SETDATE")){
    Serial.print(CMD_START_CHAR);
    Serial.print(cmd);
    Serial.println(CMD_END_CHAR);
  }
  else {
    out.println("ERR");
  }
}

String getPendingString(){
  DEBUG_PRINTLN("pending string function");
  String out = "";
  if(disconnectCount>=1){
    out+="PENDD";
  }
  else{
    out+="PENDC";
  }
  for(int i=0;i<MAX_CALLERS;i++){
    out+=pendingCaller(i);
    out+="|";
    out+=data.callers[i].previous;
    out+=",";
  }
  DEBUG_PRINTLN(out);
  return out;
}

void handleSetQueue(const String &cmd, Stream &out) {
  int first = cmd.indexOf('|');
  int second = cmd.indexOf('|', first + 1);
  if (second < 0) { out.println("ERR"); return; }

  int qi = cmd.substring(first + 1, second).toInt();
  if (qi < 0 || qi >= MAX_QUEUES) { out.println("ERR"); return; }

  Queue &q = data.queues[qi];

  int idx = second + 1;
  while (idx < cmd.length()) {
    int kEnd = cmd.indexOf('|', idx);
    if (kEnd < 0) break;
    String key = cmd.substring(idx, kEnd);

    int vStart = kEnd + 1;
    int vEnd = cmd.indexOf('|', vStart);
    String val = (vEnd < 0) ? cmd.substring(vStart) : cmd.substring(vStart, vEnd);

    if      (key == "START")   q.start = val.toInt();
    else if (key == "END")     q.end = val.toInt();
    else if (key == "CURRENT") q.current = val.toInt();
    else if (key == "CALLED")  q.called = val.toInt();
    else if (key == "CYCLE")   q.cycle = val.toInt();
    else if (key == "NAME"){
      if(val.length()>=30){
        val = val.substring(0,29);
      }
      DEBUG_PRINTLN(String("Setting queue name for")+qi);
      for(int j=0;j<val.length();j++){
        DEBUG_PRINTLN(val.charAt(j));
        q.serviceName[j] = val.charAt(j);
        DEBUG_PRINTLN(q.serviceName[j]);
      }
      q.serviceName[val.length()] = 0;
    }

    if (vEnd < 0) break;
    idx = vEnd + 1;
  }

  saveToEEPROM();
  out.println("OK");
}


void handleSetCaller(const String &cmd, Stream &out) {
  int first = cmd.indexOf('|');
  int second = cmd.indexOf('|', first + 1);
  if (second < 0) { out.println("ERR"); return; }

  int ci = cmd.substring(first + 1, second).toInt();
  if (ci < 0 || ci >= MAX_CALLERS) { out.println("ERR"); return; }

  Caller &c = data.callers[ci];
  String rest = cmd.substring(second + 1);

  if (rest.startsWith("COUNTER|")) {
    c.CounterNumber = rest.substring(8).toInt();
  }
  else if (rest.startsWith("QUEUES|")) {
    for (int i = 0; i < 4; i++) c.queues[i] = 4;

    int idx = 7;
    int pos = 0;
    while (idx < rest.length() && pos < 4) {
      int next = rest.indexOf(',', idx);
      String v = (next < 0) ? rest.substring(idx) : rest.substring(idx, next);
      int q = v.toInt()-1;

      c.queues[pos++] = (q >= 0 && q < MAX_QUEUES) ? q : 4;
      if (next < 0) break;
      idx = next + 1;
    }
  }
  else {
    out.println("ERR");
    return;
  }

  saveToEEPROM();
  out.println("OK");
}

void handleGetCtr(Stream &out){
  for(int i=0;i<MAX_CALLERS;i++){

  }
}

void handleGetAll(Stream &out) {

  // ---- QUEUES ----
  for (int i = 0; i < MAX_QUEUES; i++) {
    Queue &q = data.queues[i];

    out.print("QUEUE|");
    out.print(i);
    out.print("|START|");   out.print(q.start);
    out.print("|END|");     out.print(q.end);
    out.print("|CURRENT|"); out.print(q.current);
    out.print("|CALLED|");  out.print(q.called);
    out.print("|CYCLE|");   out.print(q.cycle);
    out.print("|NAME|");    out.println(q.serviceName);
  }

  // ---- CALLERS ----
  for (int i = 0; i < MAX_CALLERS; i++) {
    Caller &c = data.callers[i];

    out.print("CALLER|");
    out.print(i);
    out.print("|COUNTER|"); out.print(c.CounterNumber);
    out.print("|PREV|");    out.print(c.previous);
    out.print("|QUEUES|");

    for (int q = 0; q < 4; q++) {
      out.print(c.queues[q]);
      if (q < 3) out.print("|");
    }
    out.println();
  }

  // ---- TIME ----
  out.print("TIME|");
  out.println(getTimeString());

  // ---- END MARKER (optional but useful) ----
  out.println("END");
}

void syncTime(){
  Serial.print(CMD_START_CHAR);
  Serial.print("GETDATE");
  Serial.println(CMD_END_CHAR);
}

// end of additional function defenitions