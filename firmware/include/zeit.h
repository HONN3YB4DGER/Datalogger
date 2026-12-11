#pragma once
#include "config.h"

void     zeitSynchronisieren();  //holt bei Bedarf die NTP-Zeit
bool     zeitGueltig();          //true, sobald mindestens einmal erfolgreich synchronisiert wurde
uint32_t epochJetzt();           //aktuelle Unix-Zeit (UTC, Sekunden)
