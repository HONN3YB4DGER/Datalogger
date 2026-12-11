#include <WiFi.h>
#include "config.h"


uint8_t Messung = 0; // Variable zum tracken der messungen, um den mittelwert zu bilden
uint8_t erfolgreicheMessungWP = 0;
uint8_t erfolgreicheMessungZH = 0;
uint64_t lastMillis = 0; // Variable um die Zeit zu tracken, wann die Registerwerte der Zähler ausgelesen werden sollen
uint64_t currentMillis = 0; //Variable zum speichern der aktuellen Millis

bool wpOK = false;
bool zhOK = false;

//Erstellen des RS485 Objektes, um die Modbus RTU Kommunikation zu ermöglichen
RS485Class RS485(PORT_RS485, RS485_DE__RE_PIN,-1,-1); //RS485 Objekt erstellen

//Erstellen der Modbus RTU Objekte
//Jedes Gerät hat seine eigene definition
CSE_ModbusRTU rtuWaermepumpe(&RS485, 0x00, "rtu-Waermepumpe"); 
CSE_ModbusRTU rtuZusatzheizung(&RS485, 0x00, "rtu-Zusatzheizung");


CSE_ModbusRTU_Client clientWP(rtuWaermepumpe, "rtu-Waermepumpe");
CSE_ModbusRTU_Client clientZH(rtuZusatzheizung, "rtu-Zusatzheizung");

WiFiClient Network;
MQTTClient Publisher (MQTT_PUFFER);

//Arrays um die Regiserwerte der Zähler zu speichern
uint16_t registerWaermepumpe[ANZAHL_ADRESSEN][2] = {0} ;
uint16_t registerZusatzheizung[ANZAHL_ADRESSEN][2] = {0} ;

//Array für die Register um den Mittellwert zu bilden. 
//Nach 20 Messungen wird jeder Arraywert durch die Anahl erfolgreicher Messungen
//geteilt und als JSON-Dokkument via MQTT versendet
//Die Array werden nach dem MQTT-Versand wieder auf 0 gesetzt um den Mittelwert zu bilden.
int64_t registerwaermepumpeGemittelt[ANZAHL_ADRESSEN] = {0} ;
int64_t registerzusatzheizungGemittelt[ANZAHL_ADRESSEN] = {0} ;
