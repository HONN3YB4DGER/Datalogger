#include "config.h"

#include "register_auslesen.h"
#include "modbusSetup.h"
#include "WiFi_Secrets.h"
#include "publish.h"
#include "mqttSetup.h"
#include "reader.h"
#include "puffer.h"
#include "zeit.h"

void setup() {
  PORT_SERIAL.begin(115200);
  modbusSetup();
  mqttSetup(ssid, pass, Network, IPADRESSE, MQTT_PORT);

  PORT_SERIAL.print("WLAN-Firmware: ");
  PORT_SERIAL.println(WiFi.firmwareVersion());

}

void loop() {
  Publisher.loop();
  currentMillis = millis();
  if (currentMillis -lastMillis >= interval) {
    lastMillis = currentMillis;
    wlanPruefen();
    zeitSynchronisieren();
    mqttPruefen();
    resetArrays();
    registerAuslesen();
    arrayAufsummieren();
    Messung++;
    mqttPublish();
    /*
    PORT_SERIAL.print("Puffer: ");
    PORT_SERIAL.print(pufferAnzahl());
    PORT_SERIAL.print("/");
    PORT_SERIAL.print(PUFFER_KAPAZITAET);
    PORT_SERIAL.print("  MQTT: ");
    PORT_SERIAL.println(Publisher.connected() ? "verbunden" : "getrennt");
    */
  }
}