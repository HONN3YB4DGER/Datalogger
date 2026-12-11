#include "puffer.h"

//static: nur innerhalb dieser Datei sichtbar, niemand sonst kann den Puffer "von aussen" verändern
static Datensatz puffer[PUFFER_KAPAZITAET];
static size_t kopf   = 0;  //Index, an den als Nächstes geschrieben wird
static size_t anzahl = 0;  //Anzahl belegter Einträge

static size_t indexAeltester() {
  //Der älteste Eintrag liegt "anzahl" Plätze hinter dem Kopf.
  //+ PUFFER_KAPAZITAET verhindert einen negativen Wert (size_t ist vorzeichenlos!)
  return (kopf + PUFFER_KAPAZITAET - anzahl) % PUFFER_KAPAZITAET;
}

void pufferEinfuegen(const Datensatz& neu) {
  puffer[kopf] = neu;
  kopf = (kopf + 1) % PUFFER_KAPAZITAET;

  //Ist der Puffer voll, wurde soeben der älteste Eintrag überschrieben -> anzahl bleibt gleich
  if (anzahl < PUFFER_KAPAZITAET) {
    anzahl++;
  }
}

Datensatz& pufferAeltester() {
  //Referenz statt Kopie, damit wpGueltig/zhGueltig direkt im Puffer geändert werden können
  return puffer[indexAeltester()];
}

void pufferAeltestenEntfernen() {
  //anzahl verkleinern genügt: dadurch rückt indexAeltester() automatisch eins weiter
  if (anzahl > 0) {
    anzahl--;
  }
}

bool pufferIstLeer() { return anzahl == 0; }
size_t pufferAnzahl() { return anzahl; }
