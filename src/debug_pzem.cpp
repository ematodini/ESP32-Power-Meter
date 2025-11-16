#include <Arduino.h>

// Default pins se non definiti altrove
#ifndef PZEM_RX
#define PZEM_RX 4
#endif
#ifndef PZEM_TX
#define PZEM_TX 26
#endif

// serialPZEM è definita in main.cpp
extern HardwareSerial serialPZEM;

// Inizializza la seriale del PZEM per il debug (chiamare da setup())
void initDebugPZEM() {
  serialPZEM.begin(9600, SERIAL_8N1, PZEM_RX, PZEM_TX);
  Serial.println("Debug PZEM initialized");
}

// Poll per stampare byte grezzi dal PZEM (chiamare periodicamente da loop())
void debugPZEMPoll() {
  if (serialPZEM.available()) {
    Serial.print("RAW ");
    while (serialPZEM.available()) {
      uint8_t b = serialPZEM.read();
      Serial.printf("%02X ", b);
    }
    Serial.println();
  }
  // else: non stampare nulla per ridurre il rumore
}