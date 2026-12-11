# Heat Pump Energy Monitoring

[Deutsch](README.md) | **English**

IoT system for measuring and visualising the electricity consumption of a heat pump and its auxiliary heater. Developed as a diploma thesis for the Elektrotechniker HF programme (TEKO Olten, Switzerland).

![Grafana dashboard: power overview](docs/images/grafana-zusammensetzung.png)

## Features

- Reads two energy meters via Modbus RTU (RS485)
- Polls every 15 s, stores 5-minute averages
- Buffers data on the Arduino during network outages (ring buffer, 1 h / 12 records)
- Transfers data via MQTT (QoS 1) over the Raspberry Pi's WiFi hotspot
- Stores data in PostgreSQL, one table per meter
- Visualisation in Grafana (local network only)

## System boundary

From the RS485 terminals of the meters to the display in the browser. The 230 V installation is not part of the system.

## Architecture

```mermaid
flowchart LR
    Z1["EEM-MA250 (meter 1, heat pump)"] --- BUS["RS485 / Modbus RTU"]
    Z2["EEM-MA250 (meter 2, auxiliary heater)"] --- BUS
    BUS --- MAX["MAX485"] --- ARD["Arduino Uno R4 WiFi"]
    ARD -- "MQTT (Pi hotspot)" --> MOS
    subgraph PI["Raspberry Pi 3B"]
        MOS["Mosquitto"] --> BR["Bridge (Python)"] --> DB[("PostgreSQL")] --> GR["Grafana"]
    end
```

- Topic structure: `energie/<measuring point>/messwerte` (`waermepumpe`, `zusatzheizung`)
- The Arduino sets the timestamp when a record is created (NTP, Chrony on the Raspberry Pi). Buffered records therefore keep their original capture time.
- Duplicate messages (QoS 1) are discarded via the primary key `zeit` (`ON CONFLICT DO NOTHING`).

## Hardware

| Component | Qty | Function |
|---|---|---|
| Phoenix Contact EEM-MA250 | 2 | Energy meters (meter 1: heat pump, meter 2: auxiliary heater) |
| MAX485 module | 1 | RS485-to-UART level converter |
| Arduino Uno R4 WiFi | 1 | Modbus master, data acquisition, MQTT client |
| Adapter PCB (custom design) | 1 | Carries the MAX485 on the Arduino |
| Raspberry Pi 3B (1 GB) | 1 | Broker, database, visualisation |
| Plug-in power supply (barrel jack) | 1 | Powers the Arduino |

The Arduino is mounted in its own enclosure. The Raspberry Pi sits in the network cabinet and is connected to the home network by cable.

![Arduino Uno R4 WiFi](docs/images/arduino-uno-r4.jpg)

### RS485 bus

- Both meters and the MAX485 module in parallel on a two-wire bus
- Meters: 9600 baud, 8E1, Modbus addresses 1 and 2
- 120 Ω termination at meter 2; the MAX485 module has its own termination
- Cable: unshielded proximity-sensor cable, not twisted pair

| Signal | Wire colour | Meter 1 / 2 | MAX485 |
|---|---|---|---|
| RS485 + (D1) | blue | terminal 15 | A |
| RS485 − (D0) | black | terminal 17 | B |

| MAX485 | Arduino Uno R4 WiFi |
|---|---|
| RO | D0 (RX, `Serial1`) |
| DI | D1 (TX, `Serial1`) |
| DE + RE | D4 |
| VCC / GND | 5 V / GND |

![Schematic Arduino - MAX485](docs/images/schema-arduino-max485.png)

Two connections were swapped in the first PCB layout. The board was fixed with jumper wires (blue: D4, white: D1):

![Modified adapter board](docs/images/adapterplatine-max485.jpg)

## Software

| Area | Technology |
|---|---|
| Firmware (`firmware/`) | C++, PlatformIO, Arduino framework (`renesas-ra`, `uno_r4_wifi`) |
| Modbus | `circuitstate/CSE_ModbusRTU`, `circuitstate/CSE_ArduinoRS485` |
| MQTT (Arduino) | `256dpi/MQTT` |
| JSON / NTP | `bblanchon/ArduinoJSON`, `arduino-libraries/NTPClient` |
| Broker | Mosquitto |
| Bridge (`gateway/`) | Python, `paho-mqtt`, `psycopg2` |
| Database | PostgreSQL |
| Visualisation | Grafana |

Protocol choice: MQTT instead of direct TCP/UDP (topics, QoS 1, the broker decouples sender and receiver).

## Measurement concept

- Poll every 15 s, average over 20 readings (5 min)
- A single failed reading invalidates the whole average
- `betriebsstunden` (operating hours) is not averaged (current value)
- The database stores raw values (scaled integers); conversion to physical units happens in Grafana

| Register | Quantity | Scaling |
|---|---|---|
| `0xC550` | Operating hours | /100 (h) |
| `0xC558` | Voltage L1-N | /100 (V) |
| `0xC560` | Current L1 | mA |
| `0xC570` | Active power | /100 (kW) |
| `0xC576` | Reactive power | /100 (kVar) |
| `0xC57C` | Apparent power | /100 (kVA) |
| `0xC582` | Power factor | /1000 |
| `0xC65C` | Total active energy | kWh |

## Requirements (excerpt from the specification)

| Requirement | Target | Result |
|---|---|---|
| Sampling interval | 5 min | met (spacing 5:00 to 5:04 min) |
| History | ≥ 1 year, full resolution | PostgreSQL, raw values |
| Continuous operation | ≥ 7 days, < 1 % missing values | 0.15 % missing per meter |
| Measurement accuracy | Register comparison with meter display | done |
| Buffer | 6 h (72 records) | **1 h (12 records)**, not met |
| Recovery | automatic | systemd services, active after reboot without intervention |

Details and test reports: see the diploma documentation (chapters 8 and 9, in German).

## Database

Database `energie`, tables `waermepumpe` and `zusatzheizung` with identical schema:

| Column | Type |
|---|---|
| `zeit` | `timestamp with time zone`, primary key, default `now()` |
| `betriebsstunden` | `integer` |
| `spannung_l1n_v` | `integer` |
| `strom_l1_a` | `integer` |
| `wirkleistung_kw` | `integer` |
| `blindleistung_kvar` | `integer` |
| `scheinleistung_kva` | `integer` |
| `leistungsfaktor` | `integer` |
| `wirkenergie_kwh` | `double precision` |

Users: `mqtt_bridge` (INSERT only), `grafana_reader` (read only).

## Installation

### Raspberry Pi

```bash
sudo apt install mosquitto postgresql python3-paho-mqtt python3-psycopg2
sudo systemctl enable mosquitto postgresql
```

- Set the WiFi country to CH (`sudo raspi-config`, Localisation Options), then create the hotspot with `nmcli`
- Mosquitto: set in `/etc/mosquitto/conf.d/local.conf`:
  ```
  listener 1883
  allow_anonymous true
  ```
  (acceptable only because the broker is reachable solely within the hotspot network)
- Time server: Chrony (the Arduino syncs its clock from the Pi)
- PostgreSQL: create database `energie`, tables and users as described in "Database"
- Bridge:
  1. Create `gateway/custom_secrets.py` (`password = "..."`, not in the repo)
  2. Set it up as systemd service `mqttbridge.service` and enable it with `sudo systemctl enable mqttbridge.service`

### Arduino

1. Install VS Code with PlatformIO, open the `firmware/` folder (libraries are pulled from `platformio.ini`)
2. Copy `firmware/include/WiFi_Secrets.h.example` to `WiFi_Secrets.h` and enter the SSID/password of the Pi hotspot
3. Check broker IP and NTP server in `firmware/include/config.h`
4. Flash the firmware (`pio run -t upload`)

### Grafana

1. PostgreSQL data source: host `localhost:5432`, database `energie`, user `grafana_reader`
2. Dashboard with variable `zaehler` (custom: `waermepumpe`, `zusatzheizung`) and one query per panel, e.g.:
   ```sql
   SELECT zeit AS time, wirkleistung_kw / 100.0 AS "Wirkleistung"
   FROM public.${zaehler:raw}
   WHERE $__timeFilter(zeit)
   ORDER BY 1;
   ```
3. Open in a browser: `http://<IP of the Raspberry Pi>:3000`

![Dashboard: averages and consumption](docs/images/grafana-durchschnitte.png)

## Configuration

| Parameter | File | Description |
|---|---|---|
| `ssid`, `pass` | `firmware/include/WiFi_Secrets.h` | WiFi credentials (not in the repo) |
| `IPADRESSE`, `MQTT_PORT` | `firmware/include/config.h` | Broker |
| `NTP_SERVER` | `firmware/include/config.h` | Time server (Raspberry Pi) |
| `ADRESSE_WP`, `ADRESSE_ZH` | `firmware/include/config.h` | Modbus addresses of the meters (1 and 2) |
| `interval` | `firmware/include/config.h` | Polling interval, 15000 ms |
| `PUFFER_DAUER_MS` | `firmware/include/config.h` | Buffer duration, 1 h |
| `password` | `gateway/custom_secrets.py` | Bridge database password (not in the repo) |

## Known limitations

- The buffer covers only 1 h instead of 6 h (RAM; complete messages are stored). It lives in RAM and is lost if the Arduino loses power
- During a WiFi outage `WiFi.begin()` blocks for about 22 s each time, so the 5-minute grid is not kept (spacing about 7:33 min); buffered values are still delivered completely afterwards
- Modbus exception responses are not counted
- The RS485 cable is unshielded and not routed separately from the 230 V installation
- Mosquitto runs without authentication (hotspot network only)
- No automatic database backup

## License

[MIT](LICENSE)

## Author

Manuel Dreyer, Elektrotechniker HF, TEKO Olten
