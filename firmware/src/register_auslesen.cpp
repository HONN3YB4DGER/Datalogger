#include <Arduino.h>
#include "register_auslesen.h"
#include "config.h"

bool register_auslesen(CSE_ModbusRTU_Client* client, uint16_t adresse, uint8_t anzahl_bytes, uint16_t* Speicherarray) {
  int result = client->readHoldingRegister(adresse, anzahl_bytes, Speicherarray);
  return result != -1;
}