#include "config.h"
#include "reader.h"
#include "register_auslesen.h"
#include "puffer.h"
#include "zeit.h"
#include "publish.h"

void resetArrays(){
    //Zurücksetzen der Registerarrays auf 0, um Sicherzustellen
    //dass anschliessend keine alten Werte in die Mittelwertbildung einfließen.
    memset(registerWaermepumpe, 0, sizeof(registerWaermepumpe));
    memset(registerZusatzheizung, 0, sizeof(registerZusatzheizung)); 
}

void registerAuslesen(){
    //Auslesen der Registerwerte der Wärmepumpe und der Zusatzheizung

    wpOK = zhOK = true;
  for (size_t i = 0 ; i < sizeof(ADRESSEN) / sizeof(ADRESSEN[0]) ; i++) {
    if(!register_auslesen(&clientWP, ADRESSEN[i], 2, registerWaermepumpe[i])) wpOK = false;
    if(!register_auslesen(&clientZH, ADRESSEN[i], 2, registerZusatzheizung[i])) zhOK = false;
  }
}

void arrayAufsummieren(){
  //Aufsummieren der Registerwerte, damit später von jedem Array
  //der Mittelwert gebildet werden kann.
    
  if (wpOK == true){
    for (size_t i = 0; i < ANZAHL_ADRESSEN; i++){
      registerwaermepumpeGemittelt[i] += zusammenfuegen(registerWaermepumpe[i]);
    }
    erfolgreicheMessungWP++;
  }
   
  if (zhOK == true){
    for (size_t i = 0; i < ANZAHL_ADRESSEN; i++){
      registerzusatzheizungGemittelt[i] += zusammenfuegen(registerZusatzheizung[i]);
    }
     erfolgreicheMessungZH++;
  }
}

static Datensatz datensatzErstellen(){
  Datensatz d;
  d.erstelltMillis = millis();
  d.wpGueltig = erfolgreicheMessungWP > 0;
  d.zhGueltig = erfolgreicheMessungZH > 0;

  //Index 0 (Betriebsstunden): aktueller Wert statt Mittelwert, wie bisher
  d.werteWP[0] = zusammenfuegen(registerWaermepumpe[0]);
  d.werteZH[0] = zusammenfuegen(registerZusatzheizung[0]);

  for (size_t i = 1; i < ANZAHL_ADRESSEN; i++){
    d.werteWP[i] = d.wpGueltig ? (int32_t)(registerwaermepumpeGemittelt[i] / erfolgreicheMessungWP) : 0;
    d.werteZH[i] = d.zhGueltig ? (int32_t)(registerzusatzheizungGemittelt[i] / erfolgreicheMessungZH) : 0;
  }
  d.werteWP[7] = zusammenfuegen(registerWaermepumpe[7]); //7 da die wirkenergie an Stelle 7 im array steht.
  d.werteZH[7] = zusammenfuegen(registerZusatzheizung[7]);
  return d;
}

static void pufferAbarbeiten(){
  if (pufferIstLeer()) return;

  if (!zeitGueltig()) return; //Ohne gültige Zeit wird nichts gesendet

  //Verbindung sicherstellen. Schlägt sie fehl, bleibt alles im Puffer für den nächsten Versuch.
  if (!Publisher.connected() && !Publisher.connect("Arduino")) return;

  while (!pufferIstLeer()){
    Datensatz& d = pufferAeltester();
    uint32_t zeitstempel = epochJetzt() - (millis() - d.erstelltMillis) / 1000;

    if (d.wpGueltig){
      if (!publishWerte("energie/waermepumpe/messwerte", d.werteWP, zeitstempel)) return;

        PORT_SERIAL.print("Publish WP fehlgeschlagen, lastError: ");
        PORT_SERIAL.println(Publisher.lastError());

      d.wpGueltig = false; //schon gesendet -> beim nächsten Versuch nicht doppelt senden
    }
    if (d.zhGueltig){
      if (!publishWerte("energie/zusatzheizung/messwerte", d.werteZH, zeitstempel)) return;

        PORT_SERIAL.print("Publish WP fehlgeschlagen, lastError: ");
        PORT_SERIAL.println(Publisher.lastError());


      d.zhGueltig = false;
    }

    pufferAeltestenEntfernen(); //erst jetzt, da beide Teile sicher angekommen sind
    Publisher.loop();


    if (!zeitGueltig()){
    PORT_SERIAL.println("Senden übersprungen: keine gültige Zeit");
    return;
  }

  }
}

void mqttPublish(){
  //Alle 20 Messungen: Mittelwerte als Datensatz in den Puffer legen
  if (Messung >= AnzahlMessungenProMittelwert){
    pufferEinfuegen(datensatzErstellen());

    memset(registerwaermepumpeGemittelt, 0, sizeof(registerwaermepumpeGemittelt));
    memset(registerzusatzheizungGemittelt, 0, sizeof(registerzusatzheizungGemittelt));
    Messung = erfolgreicheMessungWP = erfolgreicheMessungZH = 0;
  }

  //Bei jedem Intervall (15 s) versuchen, den Puffer zu leeren
  pufferAbarbeiten();
}