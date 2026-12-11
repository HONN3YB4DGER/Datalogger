#pragma once
#include "config.h"

//Ein Datensatz entspricht einem Sendezyklus (= 20 Messungen)
struct Datensatz {
  uint32_t erstelltMillis;            //millis() beim Erstellen, für das Alter beim Senden
  int32_t  werteWP[ANZAHL_ADRESSEN];  //Index 0 = Betriebsstunden (aktuell), Rest = Mittelwerte
  int32_t  werteZH[ANZAHL_ADRESSEN];
  bool     wpGueltig;                 //false = keine erfolgreiche Messung ODER bereits gesendet
  bool     zhGueltig;
};

void       pufferEinfuegen(const Datensatz& neu);
Datensatz& pufferAeltester();
void       pufferAeltestenEntfernen();
bool       pufferIstLeer();
size_t     pufferAnzahl();
