// void processData(String data,uint8_t source,int replay){
//   if(replay){
//     if(outData!=""){
//       Packet packet = createDataPacket(outData,0x11,0,0);
//       LoRa_sendPacket(packet);
//       outData = "";
//     }
//   }
//   previousData = millis();
//   if(data.startsWith("PEND")){
//     int callIndex = (DEVICE_ADDRESS&0x0F)-1;
//     DEBUG_PRINTLN("pending token commnad");
//     DEBUG_PRINTLN(data);
//     data = data.substring(4);
//     int currIndex=0;
//     String process = "";
//     DEBUG_PRINT("index of caller: ");
//     DEBUG_PRINTLN(callIndex);
//     while(data!=""&&(currIndex<=callIndex)){
//       DEBUG_PRINT("data: ");
//       DEBUG_PRINTLN(data);
//       DEBUG_PRINT("currIndex: ");
//       DEBUG_PRINTLN(currIndex);
//       if(data.indexOf(",")!=-1){
//         process = data.substring(0,data.indexOf(","));
//         data = data.substring(data.indexOf(",")+1);
//       }
//       else{
//         String process = data;
//         data = "";
//       }
//       currIndex++;
//     }
//     pending = process.substring(0,process.indexOf("|"));
//     previous = process.substring(process.indexOf("|")+1);
//     showLCD();
//   }
// }

// void processCommand(String data,uint8_t source){
//   // DEBUG_PRINT("command: ");
//   // DEBUG_PRINTLN(data);
//   if(data==("REGISTER")){
//     if(currentState==STATE_UNREGISTERED){
//       currentState = STATE_REGISTER_MESSAGE_RECEIVED;
//       registerStartMillis = millis();
//       registerDelayDuration = random(0, 200);
//     }
//   }
//   else if(data==("REGISTERACK")){
//     currentState = STATE_REGISTERED;
//     DEBUG_PRINTLN("device registered");
//   }
// }

