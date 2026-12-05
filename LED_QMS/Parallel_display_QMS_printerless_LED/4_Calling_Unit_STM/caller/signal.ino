// FIFOQueue<Packet> inboundPacketQueue(5);

// void LoRa_rxMode(){
//   LoRa.enableInvertIQ();                // active invert I and Q signals
//   LoRa.receive();                       // set receive mode
// }

// void LoRa_txMode(){
//   LoRa.idle();                          // set standby mode
//   LoRa.disableInvertIQ();               // normal mode
// }

// void LoRa_sendMessage(String message) {
//   LoRa_txMode();                        // set tx mode
//   LoRa.beginPacket();                   // start packet
//   LoRa.print(message);                  // add payload
//   LoRa.endPacket(true);                 // finish packet and send it
// }

// void LoRa_sendPacket(Packet packet){
//   packet.setSource(DEVICE_ADDRESS);
//   if(packet.validate()==0){
//     LoRa_sendMessage(packet.serialize());
//     DEBUG_PRINTLN("packet has been sent");
//   }
//   else{
//     // debug messages
//     DEBUG_PRINTLN("packet not sent because it's invalid");
//   }
// }

// Packet createDataPacket(String data,uint8_t destination,int broadcast,int deviceBroadCast){
//   Packet packet;
//   packet.setData(data);
//   packet.setSource(DEVICE_ADDRESS);
//   packet.setDestination(destination);
//   packet.setFlag(Packet::DTA);
//   if(broadcast){
//     packet.setFlag(Packet::BCT);
//   }
//   if(deviceBroadCast){
//     packet.setFlag(Packet::DBCT);
//   }
//   return packet;
// }

// Packet createCommandPacket(String data,uint8_t destination,int broadcast,int deviceBroadCast){
//   Packet packet;
//   packet.setData(data);
//   packet.setSource(DEVICE_ADDRESS);
//   packet.setDestination(destination);
//   packet.setFlag(Packet::CMD);
//   if(broadcast){
//     packet.setFlag(Packet::BCT);
//   }
//   if(deviceBroadCast){
//     packet.setFlag(Packet::DBCT);
//   }
//   return packet;
// }

// void onReceive(int packetSize) {
//   // DEBUG_PRINTLN("On receive function");
//   String message = "";

//   while (LoRa.available()) {
//     message += (char)LoRa.read();
//   }
//   // DEBUG_PRINT("Raw packet: ");
//   // DEBUG_PRINTLN(message);
//   bool success;
//   Packet packet = Packet::deserialize(message, success);
//   if(packet.validate()==0){
//     // DEBUG_PRINTLN("Valid packet");
//     // DEBUG_PRINTLN(packet.parsePacket());
//     if(packet.getDestination()==DEVICE_ADDRESS || packet.isFlagSet(Packet::BCT) || (packet.isFlagSet(Packet::DBCT)&&((packet.getDestination()&0xF0)==(DEVICE_ADDRESS&0xF0)))){
//       // DEBUG_PRINTLN("message for self");
//       inboundPacketQueue.enqueue(packet);
//       // implement ack mechanism if needed
//     }
//     else{
//       //debug messages
//       DEBUG_PRINTLN("message not for the device");
//     }
//   }
//   else{
//     // debug messages
//     if(packet.validate()==1){
//       DEBUG_PRINTLN("Invalid packet due to length");
//     }
//     else{
//       DEBUG_PRINTLN("Invalid packet due to checksum");
//     }
//   }
// }

// void processNextPacket(){
//   if(!inboundPacketQueue.isEmpty()){
//     Packet packet = inboundPacketQueue.dequeue();
//     // DEBUG_PRINTLN("processing packet: ");
//     // DEBUG_PRINTLN(packet.parsePacket());
//     // DEBUG_PRINTLN(packet.getSource());
//     if(packet.isFlagSet(Packet::DTA)){
//       DEBUG_PRINTLN("Data packet");
//       if(packet.isFlagSet(Packet::BCT)||packet.isFlagSet(Packet::DBCT)){
//         processData(packet.getData(),packet.getSource(),0);
//       }
//       else{
//         processData(packet.getData(),packet.getSource(),1);
//       }
//     }
//     else if(packet.isFlagSet(Packet::CMD)){
//       // DEBUG_PRINTLN("Command packet");
//       processCommand(packet.getData(),packet.getSource());
//     }
//   }
// }

// // void sendNextPacket(){
// //   if(!outboundPacketQueue.isEmpty()){
// //     Packet packet = outboundPacketQueue.dequeue();
// //     DEBUG_PRINTLN("sending packet :");
// //     DEBUG_PRINTLN(packet.parsePacket());
// //     LoRa_sendPacket(packet);
// //   }
// // }

// void onTxDone() {
//   LoRa_rxMode();
//   DEBUG_PRINTLN("TxDone");
// }