#pragma once
#include <Arduino.h>

//void publishGemittelt(const char* topic, int64_t gemittelt[], uint16_t aktuell [][2]);

bool publishWerte(const char* topic, const int32_t werte[], uint32_t zeitstempel);
