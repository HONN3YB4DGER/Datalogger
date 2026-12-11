#include <NTPClient.h>
#include <WiFiUdp.h>
#include "zeit.h"

static uint32_t epochBeiSync  = 0;     //NTP-Zeit beim letzten erfolgreichen Sync
static uint32_t millisBeiSync = 0;     //millis() beim letzten erfolgreichen Sync
static bool     synchronisiert = false;



//NTP-Client über UDP. Zeitversatz 0 -> UTC, die Umrechnung in Lokalzeit macht die Datenbank
static WiFiUDP   ntpUDP;
static NTPClient ntpClient(ntpUDP, NTP_SERVER, 0);
static bool      ntpGestartet = false;


//Plausibilitätsgrenze (14.11.2023). Kleinere Werte bedeuten: das Modul hat noch keine NTP-Zeit
constexpr uint32_t EPOCH_MINIMUM = 1700000000UL;

void zeitSynchronisieren(){
  //Nur synchronisieren, wenn noch nie erfolgreich oder das Intervall abgelaufen ist
  bool faellig = !synchronisiert || (millis() - millisBeiSync >= NTP_SYNC_INTERVALL_MS);
  if (!faellig) return;
  if (WiFi.status() != WL_CONNECTED) return;

    //UDP-Socket erst öffnen, wenn das WLAN steht
  if (!ntpGestartet){
    ntpClient.begin();
    ntpGestartet = true;
  }


  //forceUpdate() fragt sofort an (blockiert max. ca. 1 s).
  //update() würde nur nach dem bibliothekseigenen Intervall anfragen. Das Intervall regeln wir aber selbst.
  if (!ntpClient.forceUpdate()){
    PORT_SERIAL.println("NTP: keine Antwort vom Server");
    return;
  }

  unsigned long epoch = ntpClient.getEpochTime();
  //PORT_SERIAL.print("NTP-Antwort: ");
  //PORT_SERIAL.println(epoch);
  if (epoch < EPOCH_MINIMUM) return;   //0 oder unplausibel -> beim nächsten Intervall erneut versuchen

  epochBeiSync   = epoch;
  millisBeiSync  = millis();
  synchronisiert = true;
}

bool zeitGueltig(){ return synchronisiert; }

uint32_t epochJetzt(){
  //Vergangene Zeit seit dem Sync aufaddieren.
  //Die Subtraktion mit uint32_t funktioniert auch über den millis()-Überlauf (49,7 Tage) hinweg.
  return epochBeiSync + (millis() - millisBeiSync) / 1000;
}
