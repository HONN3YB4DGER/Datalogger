# Energiemonitoring Wärmepumpe

**Deutsch** | [English](README.en.md)

IoT-System zur Erfassung und Darstellung des Stromverbrauchs einer Wärmepumpe und ihrer Zusatzheizung. Entstanden als Diplomarbeit im Studiengang Elektrotechniker HF (TEKO Olten).

![Grafana-Dashboard: Zusammensetzung](docs/images/grafana-zusammensetzung.png)

## Funktionen

- Auslesen von zwei Energiemessern über Modbus RTU (RS485)
- Abfrage alle 15 s, Speicherung als 5-Minuten-Mittelwert
- Zwischenspeicherung auf dem Arduino bei Netzwerkausfall (Ringpuffer, 1 h / 12 Datensätze)
- Übertragung per MQTT (QoS 1) über den WLAN-Hotspot des Raspberry Pi
- Speicherung in PostgreSQL, eine Tabelle pro Zähler
- Visualisierung in Grafana (nur im lokalen Netz)

## Systemgrenze

Von den RS485-Klemmen der Zähler bis zur Darstellung im Browser. Die 230-V-Installation ist nicht Teil des Systems.

## Architektur

```mermaid
flowchart LR
    Z1["EEM-MA250 (Zähler 1, Wärmepumpe)"] --- BUS["RS485 / Modbus RTU"]
    Z2["EEM-MA250 (Zähler 2, Zusatzheizung)"] --- BUS
    BUS --- MAX["MAX485"] --- ARD["Arduino Uno R4 WiFi"]
    ARD -- "MQTT (WLAN-Hotspot des Pi)" --> MOS
    subgraph PI["Raspberry Pi 3B"]
        MOS["Mosquitto"] --> BR["Bridge (Python)"] --> DB[("PostgreSQL")] --> GR["Grafana"]
    end
```

- Topic-Struktur: `energie/<messstelle>/messwerte` (`waermepumpe`, `zusatzheizung`)
- Zeitstempel setzt der Arduino beim Erfassen (NTP, Chrony auf dem Raspberry Pi). Nachgelieferte Werte behalten so ihren Erfassungszeitpunkt.
- Doppelte Nachrichten (QoS 1) werden über den Primärschlüssel `zeit` verworfen (`ON CONFLICT DO NOTHING`).

## Hardware

| Komponente | Anzahl | Funktion |
|---|---|---|
| Phoenix Contact EEM-MA250 | 2 | Energiemesser (Zähler 1: Wärmepumpe, Zähler 2: Zusatzheizung) |
| MAX485-Modul | 1 | RS485-zu-UART-Pegelwandler |
| Arduino Uno R4 WiFi | 1 | Modbus-Master, Datenerfassung, MQTT-Client |
| Adapterplatine (Eigenentwurf) | 1 | Aufnahme des MAX485 auf dem Arduino |
| Raspberry Pi 3B (1 GB) | 1 | Broker, Datenbank, Visualisierung |
| Netzgerät mit Rundstecker | 1 | Versorgung Arduino |

Der Arduino sitzt in einem eigenen Gehäuse. Der Raspberry Pi steht im Netzwerkschrank und ist per Kabel am Heimnetz angeschlossen.

![Arduino Uno R4 WiFi](docs/images/arduino-uno-r4.jpg)

### RS485-Bus

- Beide Zähler und das MAX485-Modul parallel an einem Zweidrahtbus
- Zähler: 9600 Baud, 8E1, Modbus-Adressen 1 und 2
- Abschluss (120 Ω) am Zähler 2; das MAX485-Modul bringt seinen Abschluss mit
- Leitung: ungeschirmtes Initiatorkabel, kein Twisted-Pair

| Signal | Aderfarbe | Zähler 1 / 2 | MAX485 |
|---|---|---|---|
| RS485 + (D1) | blau | Klemme 15 | A |
| RS485 − (D0) | schwarz | Klemme 17 | B |

| MAX485 | Arduino Uno R4 WiFi |
|---|---|
| RO | D0 (RX, `Serial1`) |
| DI | D1 (TX, `Serial1`) |
| DE + RE | D4 |
| VCC / GND | 5 V / GND |

![Schema Arduino - MAX485](docs/images/schema-arduino-max485.png)

Beim ersten PCB-Layout waren zwei Verbindungen vertauscht. Die Platine wurde mit Fädeldrähten korrigiert (blau: D4, weiss: D1):

![Modifizierte Adapterplatine](docs/images/adapterplatine-max485.jpg)

## Software

| Bereich | Technologie |
|---|---|
| Firmware (`firmware/`) | C++, PlatformIO, Arduino-Framework (`renesas-ra`, `uno_r4_wifi`) |
| Modbus | `circuitstate/CSE_ModbusRTU`, `circuitstate/CSE_ArduinoRS485` |
| MQTT (Arduino) | `256dpi/MQTT` |
| JSON / NTP | `bblanchon/ArduinoJSON`, `arduino-libraries/NTPClient` |
| Broker | Mosquitto |
| Bridge (`gateway/`) | Python, `paho-mqtt`, `psycopg2` |
| Datenbank | PostgreSQL |
| Visualisierung | Grafana |

Protokollwahl: MQTT statt direkter TCP/UDP-Kommunikation (Topics, QoS 1, Broker entkoppelt Sender und Empfänger).

## Messkonzept

- Erfassung alle 15 s, Mittelwert über 20 Messungen (5 min)
- Eine fehlgeschlagene Messung macht den ganzen Mittelwert ungültig
- `betriebsstunden` wird nicht gemittelt (aktueller Wert)
- Die Datenbank speichert Rohwerte (skalierte Ganzzahlen); die Umrechnung erfolgt in Grafana

| Register | Grösse | Skalierung |
|---|---|---|
| `0xC550` | Betriebsstunden | /100 (h) |
| `0xC558` | Spannung L1-N | /100 (V) |
| `0xC560` | Strom L1 | mA |
| `0xC570` | Wirkleistung | /100 (kW) |
| `0xC576` | Blindleistung | /100 (kVar) |
| `0xC57C` | Scheinleistung | /100 (kVA) |
| `0xC582` | Leistungsfaktor | /1000 |
| `0xC65C` | Wirkenergie gesamt | kWh |

## Anforderungen (Auszug Pflichtenheft)

| Anforderung | Soll | Ist |
|---|---|---|
| Messintervall | 5 min | erfüllt (Abstand 5:00 bis 5:04 min) |
| Historie | ≥ 1 Jahr, volle Auflösung | PostgreSQL, Rohwerte |
| Dauerbetrieb | ≥ 7 Tage, < 1 % fehlende Werte | 0,15 % fehlend je Zähler |
| Messrichtigkeit | Registerabgleich mit Zählerdisplay | durchgeführt |
| Puffer | 6 h (72 Datensätze) | **1 h (12 Datensätze)**, nicht erfüllt |
| Wiederanlauf | automatisch | systemd-Dienste, nach Neustart ohne Eingriff aktiv |

Details und Prüfprotokolle: siehe Diplomdokumentation (Kapitel 8 und 9).

## Datenbank

Datenbank `energie`, Tabellen `waermepumpe` und `zusatzheizung` mit identischem Schema:

| Spalte | Typ |
|---|---|
| `zeit` | `timestamp with time zone`, Primärschlüssel, Default `now()` |
| `betriebsstunden` | `integer` |
| `spannung_l1n_v` | `integer` |
| `strom_l1_a` | `integer` |
| `wirkleistung_kw` | `integer` |
| `blindleistung_kvar` | `integer` |
| `scheinleistung_kva` | `integer` |
| `leistungsfaktor` | `integer` |
| `wirkenergie_kwh` | `double precision` |

Benutzer: `mqtt_bridge` (nur INSERT), `grafana_reader` (nur lesen).

## Installation

### Raspberry Pi

```bash
sudo apt install mosquitto postgresql python3-paho-mqtt python3-psycopg2
sudo systemctl enable mosquitto postgresql
```

- WLAN-Land auf CH stellen (`sudo raspi-config`, Localisation Options), dann Hotspot mit `nmcli` einrichten
- Mosquitto: in `/etc/mosquitto/conf.d/local.conf` setzen:
  ```
  listener 1883
  allow_anonymous true
  ```
  (nur vertretbar, weil der Broker nur im Hotspot-Netz erreichbar ist)
- Zeitserver: Chrony (Arduino synchronisiert über den Pi)
- PostgreSQL: Datenbank `energie`, Tabellen und Benutzer gemäss Abschnitt «Datenbank» anlegen
- Bridge:
  1. `gateway/custom_secrets.py` anlegen (`password = "..."`, nicht im Repo)
  2. als systemd-Dienst `mqttbridge.service` einrichten und mit `sudo systemctl enable mqttbridge.service` aktivieren

### Arduino

1. VS Code mit PlatformIO installieren, Ordner `firmware/` öffnen (Bibliotheken kommen aus `platformio.ini`)
2. `firmware/include/WiFi_Secrets.h.example` nach `WiFi_Secrets.h` kopieren und SSID/Passwort des Pi-Hotspots eintragen
3. Broker-IP und NTP-Server in `firmware/include/config.h` prüfen
4. Firmware flashen (`pio run -t upload`)

### Grafana

1. Datenquelle PostgreSQL: Host `localhost:5432`, Datenbank `energie`, Benutzer `grafana_reader`
2. Dashboard mit Variable `zaehler` (Custom: `waermepumpe`, `zusatzheizung`) und Panels je Abfrage, z. B.:
   ```sql
   SELECT zeit AS time, wirkleistung_kw / 100.0 AS "Wirkleistung"
   FROM public.${zaehler:raw}
   WHERE $__timeFilter(zeit)
   ORDER BY 1;
   ```
3. Aufruf im Browser: `http://<IP des Raspberry Pi>:3000`

![Dashboard: Durchschnitte und Verbrauch](docs/images/grafana-durchschnitte.png)

## Konfiguration

| Parameter | Datei | Beschreibung |
|---|---|---|
| `ssid`, `pass` | `firmware/include/WiFi_Secrets.h` | WLAN-Zugang (nicht im Repo) |
| `IPADRESSE`, `MQTT_PORT` | `firmware/include/config.h` | Broker |
| `NTP_SERVER` | `firmware/include/config.h` | Zeitserver (Raspberry Pi) |
| `ADRESSE_WP`, `ADRESSE_ZH` | `firmware/include/config.h` | Modbus-Adressen der Zähler (1 und 2) |
| `interval` | `firmware/include/config.h` | Abfrageintervall, 15000 ms |
| `PUFFER_DAUER_MS` | `firmware/include/config.h` | Pufferdauer, 1 h |
| `password` | `gateway/custom_secrets.py` | DB-Passwort der Bridge (nicht im Repo) |

## Bekannte Einschränkungen

- Puffer überbrückt nur 1 h statt 6 h (RAM, Nachrichten werden fertig gebildet gespeichert); er liegt im RAM und geht bei Spannungsausfall des Arduino verloren
- Bei WLAN-Ausfall blockiert `WiFi.begin()` jeweils ca. 22 s; das 5-Minuten-Raster wird dann nicht eingehalten (Abstand ca. 7:33 min), gepufferte Werte werden trotzdem vollständig nachgeliefert
- Modbus-Ausnahmeantworten werden nicht gezählt
- Die RS485-Leitung ist ungeschirmt und nicht getrennt von der 230-V-Installation verlegt
- Mosquitto läuft ohne Authentifizierung (nur im Hotspot-Netz)
- Kein automatisches Datenbank-Backup

## Lizenz

[MIT](LICENSE)

## Autor

Manuel Dreyer, Elektrotechniker HF, TEKO Olten
