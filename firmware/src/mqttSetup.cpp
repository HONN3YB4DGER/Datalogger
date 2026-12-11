#include "config.h"
#include "mqttSetup.h"
#include "WiFi_Secrets.h"
void mqttSetup(const char* ssid_name,
               const char* password, 
               WiFiClient& client, 
              const char* IP_ADRESSE,
              const uint16_t PORT ){
  WiFi.begin(ssid_name, password);
  Publisher.begin(IP_ADRESSE, PORT, client);
  Publisher.connect("Arduino");
  }

  void wlanPruefen(){
  //Ist das WLAN getrennt, wird ein neuer Verbindungsversuch gestartet.
  //WiFi.begin() blockiert beim R4 einige Sekunden, deshalb nur aufrufen, wenn nötig.
  if (WiFi.status() == WL_CONNECTED) return;
  WiFi.disconnect();
  WiFi.begin(ssid, pass);
}



void mqttPruefen(){
  //Die MQTT-Verbindung wird unabhängig vom Puffer aufrechterhalten
  if (Publisher.connected()) return;
  if (WiFi.status() != WL_CONNECTED) return;

  if (!Publisher.connect("Arduino")){
    //Fehlercodes zur Diagnose, siehe Tabelle unten
    PORT_SERIAL.print("MQTT-Verbindung fehlgeschlagen, lastError: ");
    PORT_SERIAL.print(Publisher.lastError());
    PORT_SERIAL.print("  returnCode: ");
    PORT_SERIAL.println(Publisher.returnCode());
  }
}
