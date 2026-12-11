#pragma once
#include <Arduino.h>
#include <CSE_ArduinoRS485.h>
#include <CSE_ModbusRTU.h>
#include <MQTT.h>
#include <WiFi.h>

#define RS485_DE__RE_PIN 4  // DE und RE sind auf der Erweiterungsplatine Gebrückt
#define PORT_RS485 Serial1  // Serial 1 verewnden, Pins 0 und 1
#define PORT_SERIAL Serial  //Serielle ausgabe via USB

//Modbus Einstellungen, anhand der Zähler parametrierungen
#define MODBUS_BAUD 9600
#define MODBUS_CONFIG SERIAL_8E1 //Serial-Definition auf 8 Datenbits, gerade Parität, 1 Stopbit
#define ADRESSE_WP 0x01 // Adresse Zähler Wärmepumpesrc/
#define ADRESSE_ZH 0x02 // Adresse Zähler Zusatzheizung
#define RX_TIMEOUT_MS 150

//MQTT Puffer vergrössert von  auf 512 Bytes
//Da die Registerwerte der Zähler 2x16 bit sind,
//werden diese zusammengefügt und als 32 bit Integer via MQTT versendet.
constexpr size_t MQTT_PUFFER = 512;
#define MQTT_PORT 1883
const char* const IPADRESSE = "10.42.0.1";

//Definition der zu lesenden registeradresen
const uint16_t ADRESSEN[] = {
  0xC550, //Betriebsstunden /100
  0xC558, //Leiterspannung L1-N /100
  0xC560, //Stom L1 mA
  0xC570, //Wirkleistung L1 kW/100
  0xC576, //Blindleistung L1 kVar/100
  0xC57C, //Scheinleistung L1 kVA/100
  0xC582, //Leistungsfaktor L1 /1000   + induktic, - kapazitiv
  0xC65C, //Energieverbrauch in kWh
};

//Liste der Namen um JSON Dokumente zu erstellen, die dann via MQTT versendet werden
const char* const NAMEN[] = {
  "betriebsstunden",
  "spannung_l1n_v",
  "strom_l1_a",
  "wirkleistung_kw",
  "blindleistung_kvar",
  "scheinleistung_kva",
  "leistungsfaktor",
  "wirkenergie_kwh"
};

//Evaluieren der Grösse der Adressenliste, um die Anzahl der Adressen zu bestimmen
constexpr size_t ANZAHL_ADRESSEN = sizeof(ADRESSEN) / sizeof(ADRESSEN[0]);


constexpr uint8_t AnzahlMessungenProMittelwert = 20;
constexpr uint32_t interval = 15000; // Intervall in Millisekunden, um die Registerwerte der Zähler auszulesen
constexpr uint32_t PUFFER_DAUER_MS = 60UL * 60UL * 1000UL; //Es wird für 1 stundegepuffert
constexpr size_t PUFFER_KAPAZITAET = PUFFER_DAUER_MS / (interval * AnzahlMessungenProMittelwert); //Es werden 12 Werte gepuffert

//NTP: Die Zeit wird stündlich neu synchronisiert, um die Abweichung von millis() klein zu halten
constexpr uint32_t NTP_SYNC_INTERVALL_MS = 60UL * 60UL * 1000UL;


static_assert(PUFFER_KAPAZITAET >0, "Pufferdauer kürzer als ein Sendezyklus");

const char* const NTP_SERVER = "10.42.0.1";

extern RS485Class RS485;
extern CSE_ModbusRTU rtuWaermepumpe;
extern CSE_ModbusRTU rtuZusatzheizung;
extern CSE_ModbusRTU_Client clientWP;
extern CSE_ModbusRTU_Client clientZH;

//Arrays um die Registerwerte der Zähler zu speichern, die dann gemittelt werden
extern uint16_t registerWaermepumpe[ANZAHL_ADRESSEN][2];
extern uint16_t registerZusatzheizung[ANZAHL_ADRESSEN][2];

//Arrays um die gemittelten Registerwerte der Zähler zu speichern, die dann via MQTT versendet werden
extern int64_t registerwaermepumpeGemittelt[ANZAHL_ADRESSEN];
extern int64_t registerzusatzheizungGemittelt[ANZAHL_ADRESSEN];

extern uint8_t Messung;
extern uint64_t lastMillis;
extern u_int64_t currentMillis;
extern uint8_t erfolgreicheMessungWP;
extern uint8_t erfolgreicheMessungZH;

extern bool wpOK;
extern bool zhOK;

extern WiFiClient Network;
extern MQTTClient Publisher;

inline int32_t zusammenfuegen(uint16_t reg[2]) {
  return (int32_t)(((uint32_t)reg[0] << 16) | reg[1]);
}