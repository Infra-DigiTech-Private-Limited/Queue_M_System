#ifndef PACKET_H

#define PACKET_H
#include "queue.h"
#define VERSION_CODE 1

class Packet {
public:
    Packet() : delimiter(VERSION_CODE | 0x10), length(0), destination(0), source(0), flags(0), checksum(0), data("") {}

    enum Flags {
        CMD  = 1 << 0, // 00001
        DTA  = 1 << 1, // 00010
        ACK  = 1 << 2, // 00100
        BCT  = 1 << 3, // 01000
        DBCT = 1 << 4  // 10000
    };

    // Setter functions
    void setFlags(uint8_t byte) {
        flags = byte;
    }

    void setFlag(Flags flag) {
        flags |= flag;
    }

    void clearFlag(Flags flag) {
        flags &= ~flag;
    }

    bool isFlagSet(Flags flag) const {
        return (flags & flag) != 0;
    }

    uint8_t getFlags() const {
        return flags;
    }

    void setDelimiter(uint8_t del) {
        delimiter = del;
    }

    void setLength(uint8_t len) {
        length = len;
    }

    void setDestination(uint8_t dest) {
        destination = dest;
    }

    void setSource(uint8_t src) {
        source = src;
    }

    void setData(const String& d) {
        data = d;
        length = d.length(); // Update length based on the data length
        checksum = calculateChecksum(); // Set checksum based on the data
    }

    uint8_t getDelimiter() const {
        return delimiter;
    }

    uint8_t getLength() const {
        return length;
    }

    uint8_t getDestination() const {
        return destination;
    }

    uint8_t getSource() const {
        return source;
    }

    String getData() const {
        return data;
    }

    uint8_t getChecksum() const {
        return checksum;
    }

    // Serialize the packet to a String
    String serialize() const {
        String result="";
        if(String(delimiter, HEX).length()==1){
          result+="0";
        }
        result+=String(delimiter, HEX);
        if(String(length, HEX).length()==1){
          result+="0";
        }
        result+=String(length, HEX);
        if(String(destination, HEX).length()==1){
          result+="0";
        }
        result+=String(destination, HEX);
        if(String(source, HEX).length()==1){
          result+="0";
        }
        result+=String(source, HEX);
        if(String(flags, HEX).length()==1){
          result+="0";
        }
        result+=String(flags, HEX);
        if(String(checksum, HEX).length()==1){
          result+="0";
        }
        result+=String(checksum, HEX);
        result+=data;
        return result;
    }

    // Deserialize a String into a Packet
    static Packet deserialize(const String& str, bool& success) {
        Packet packet;
        success = false;

        if (str.length() < 11) {
            return packet; // Not enough data to be valid
        }

        // Extract fields from the serialized string
        int pos = 0;

        // Helper lambda to extract fixed-length tokens from the string
        auto extractField = [&](int len) -> String {
            String field = str.substring(pos, pos + len);
            pos += len;
            return field;
        };

        // Fixed lengths based on hex representation
        packet.delimiter = strtol(extractField(2).c_str(), nullptr, 16);
        packet.length = strtol(extractField(2).c_str(), nullptr, 16);
        packet.destination = strtol(extractField(2).c_str(), nullptr, 16);
        packet.source = strtol(extractField(2).c_str(), nullptr, 16);
        packet.flags = strtol(extractField(2).c_str(), nullptr, 16);
        packet.checksum = strtol(extractField(2).c_str(), nullptr, 16);

        // The remaining part is the data
        packet.data = str.substring(pos);

        // Basic validation (length check)
        success = (packet.length == packet.data.length());
        return packet;
    }

    String parsePacket() const {
        String result;
        result += "Delimiter: " + String(delimiter, HEX) + "\n";
        result += "Length: " + String(length, HEX) + "\n";
        result += "Destination: " + String(destination, HEX) + "\n";
        result += "Source: " + String(source, HEX) + "\n";
        result += "Flags: " + String(flags, HEX) + "\n";
        result += "Checksum: " + String(checksum, HEX) + "\n";
        result += "Data: " + data + "\n";
        return result;
    }

    uint8_t validate() const {
        uint8_t calculatedChecksum = 0;
        calculatedChecksum = calculateChecksum();
        if (length != data.length()) {
            return 1;
        }
        else if(calculatedChecksum != checksum){
          return 2;
        }
        else if((delimiter&0x0F)!=VERSION_CODE){
          return 3;
        }
        else{
          return 0;
        }
    }

private:
    uint8_t delimiter;
    uint8_t length;
    uint8_t destination;
    uint8_t source;
    uint8_t flags;
    uint8_t checksum;
    String data; // Using String for Arduino

    // Calculate checksum based on data
    uint8_t calculateChecksum() const {
        uint8_t checksum = 0;
        for (unsigned int i = 0; i < data.length(); ++i) {
            checksum ^= data[i]; // XOR each byte in the data
        }
        return checksum;
    }
};

#endif