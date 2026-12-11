#include <publish.h>
#include <config.h>
#include <ArduinoJson.h>
/*
void publishGemittelt(const char* topic, int64_t gemittelt[], uint16_t aktuell [][2]){
  JsonDocument dokument;
  
  dokument[NAMEN[0]] = zusammenfuegen(aktuell[0]);

  for (size_t i = 1; i < ANZAHL_ADRESSEN; i++){
    dokument[NAMEN[i]] = (int32_t)gemittelt[i];
  }

  char zwischenspeicher_json[MQTT_PUFFER];
  size_t len = serializeJson(dokument, zwischenspeicher_json, sizeof(zwischenspeicher_json));
  Publisher.publish(topic, zwischenspeicher_json, len);
}*/

bool publishWerte(const char* topic, const int32_t werte[], uint32_t zeitstempel){
  JsonDocument dokument;

  for (size_t i = 0; i < ANZAHL_ADRESSEN; i++){
    dokument[NAMEN[i]] = werte[i];
  }
  dokument["zeit"] = zeitstempel; //Sekunden seit Erstellung des Datensatzes

  char zwischenspeicher_json[MQTT_PUFFER];
  size_t len = serializeJson(dokument, zwischenspeicher_json, sizeof(zwischenspeicher_json));

  //QoS 1: publish() wartet auf die Bestätigung (PUBACK) vom Broker.
  //Bei QoS 0 heisst "true" nur "in den Socket geschrieben", nicht "beim Broker angekommen".
  return Publisher.publish(topic, zwischenspeicher_json, len, false, 1);
}