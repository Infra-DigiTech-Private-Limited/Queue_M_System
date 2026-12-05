// Segments
const int sega = PB12;
const int segb = PB13;
const int segc = PB14;
const int segd = PB15;
const int sege = PA8;
const int segf = PA11;
const int segg = PA12;

// Arrays to hold the pins
const int segmentPins[7] = {sega, segb, segc, segd, sege, segf, segg};

// Segment patterns for digits 0-9 and blank
const byte segmentPatterns[11] = {
  // abcdefg
  B0111111, // 0
  B0000110, // 1
  B1011011, // 2
  B1001111, // 3
  B1100110, // 4
  B1101101, // 5
  B1111101, // 6
  B0000111, // 7
  B1111111, // 8
  B1101111, // 9
  B0000000  // blank
};



int digits[TOTAL_DIGITS];




void initDisplay(){
  int i;
  //TODO: initiate Atmega328

  for(i=0;i<TOTAL_DIGITS;i++){
    digits[i]=10;
  }
  for(i=0;i<7;i++){
    pinMode(segmentPins[i],OUTPUT);
  }
  for(i=0;i<TOTAL_DIGITS;i++){
    pinMode(digit(i),OUTPUT);
  }

  for (int i = 0; i < TOTAL_DIGITS; i++) {
    digitalWrite(digit(i), HIGH);
  }
  for (int i = 0; i < 7; i++) {
    digitalWrite(segmentPins[i], HIGH);
    if(i!=0){
      digitalWrite(segmentPins[i-1], LOW);
    }
    delay(500);
  }
  delay(500);
  digitalWrite(segmentPins[7], LOW);
  for (int i = 0; i < 7; i++) {
    digitalWrite(segmentPins[i], HIGH);
  }
  delay(500);
  for (int i = 0; i < 7; i++) {
    digitalWrite(segmentPins[i], LOW);
  }
  delay(500);
  for (int i = 0; i < 7; i++) {
    digitalWrite(segmentPins[i], HIGH);
  }
  delay(500);
  for (int i = 0; i < 7; i++) {
    digitalWrite(segmentPins[i], LOW);
  }
  delay(500);
  for (int i = 0; i < TOTAL_DIGITS; i++) {
    digitalWrite(digit(i), LOW);
  }
  
  DEBUG_PRINTLN("init display done");
  addNewPair(0,0);
  addNewPair(0,0);
}

void addNewPair(int token,int counter){
  DEBUG_PRINTLN("Add new pair function");
  Pair pair;
  pair.token = token;
  pair.counter = counter;
  if(displayQueue.isFull()){
    displayQueue.dequeue();
  }
  displayQueue.enqueue(pair);
  String dataString = "";
}


void processRow(String row, int rowIndex) {
  DEBUG_PRINT("Processing row: ");
  DEBUG_PRINTLN(row);
  int token,counter;
  
  int index = row.indexOf(",");
  DEBUG_PRINT("Index: ");
  DEBUG_PRINTLN(index);
  token = row.substring(0,index).toInt();
  DEBUG_PRINT("tokenString: ");
  DEBUG_PRINTLN(row.substring(0,index));
  counter = row.substring(index+1).toInt();
  DEBUG_PRINT("counterString: ");
  DEBUG_PRINTLN(row.substring(index+1));
  DEBUG_PRINT("Token: ");
  DEBUG_PRINTLN(token);
  DEBUG_PRINT("Counter: ");
  DEBUG_PRINTLN(counter);
  // addNewPair(token,counter);
  Pair pair;
  pair.token = token;
  pair.counter = counter;
  if(displayQueue.isFull()){
    displayQueue.dequeue();
  }
  displayQueue.enqueue(pair);
}

void manageDigits(){
  int i,j;
  for(i=(TOTAL_LINES-1);i>=0;i--){
    Pair pair = displayQueue.at(i);
    String counter="",token="",tkn="",ctr="";
    // counter
    ctr+=pair.counter;
    tkn+=pair.token;

    for(j=0;j<(TOKEN_DIGITS-tkn.length());j++){
      token+=' ';
    }
    token+=tkn;

    for(j=0;j<(COUNTER_DIGITS-ctr.length());j++){
      counter+=' ';
    }
    counter+=ctr;

    for(j=0;j<counter.length();j++){
      if(counter.charAt(j)!=' '){
        digits[getCounterDigitPos(i+1,j+1)-1] = counter.charAt(j) - '0';
      }
      else{
        digits[getCounterDigitPos(i+1,j+1)-1] = 10;
      }
    }
    
    for(j=0;j<token.length();j++){
      if(token.charAt(j)!=' '){
        digits[getTokenDigitPos(i+1,j+1)-1] = token.charAt(j) - '0';
      }
      else{
        digits[getTokenDigitPos(i+1,j+1)-1] = 10;
      }
    }
  }
}

int sevenSegFlag = 0;
int currentDigit = 0;

void displayProcess(){
  if(sevenSegFlag==0){
    digitalWrite(digit(currentDigit),LOW);
    currentDigit = (currentDigit+1)%TOTAL_DIGITS;
    sevenSegFlag=1;
  }
  else{
    digitalWrite(sega,((segmentPatterns[digits[currentDigit]]&(1<<0))!=0));
    digitalWrite(segb,((segmentPatterns[digits[currentDigit]]&(1<<1))!=0));
    digitalWrite(segc,((segmentPatterns[digits[currentDigit]]&(1<<2))!=0));
    digitalWrite(segd,((segmentPatterns[digits[currentDigit]]&(1<<3))!=0));
    digitalWrite(sege,((segmentPatterns[digits[currentDigit]]&(1<<4))!=0));
    digitalWrite(segf,((segmentPatterns[digits[currentDigit]]&(1<<5))!=0));
    digitalWrite(segg,((segmentPatterns[digits[currentDigit]]&(1<<6))!=0));
    digitalWrite(digit(currentDigit),HIGH);
    sevenSegFlag=0;
  }
}