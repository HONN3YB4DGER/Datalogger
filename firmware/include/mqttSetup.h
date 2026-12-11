#pragma once
#include "config.h"

  void mqttSetup(const char* ssid_name, 
                const char* password, 
                WiFiClient& client,
                const char* IP_ADRESSE,
                const uint16_t PORT);
  void wlanPruefen();
  void mqttPruefen();