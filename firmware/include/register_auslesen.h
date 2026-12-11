#pragma once

#include <Arduino.h>
#include <CSE_ModbusRTU.h>
#include "config.h"


//Funktion zum effektiven auslesen der Register. Bool wird benutzt um zu kontrollieren, ob der Lesevorgang erfolgreich war,
//damit der Mittellwert korrekt gebildet werden kann. 
bool register_auslesen(CSE_ModbusRTU_Client* client, uint16_t adresse, uint8_t anzahl_bytes, uint16_t* Speicherarray);