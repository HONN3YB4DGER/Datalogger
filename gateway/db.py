from paho.mqtt import client as mqttclient
import json
import psycopg2
from psycopg2 import sql
import datetime
import custom_secrets

client_id = "mqtt-bridge"
port = 1883
broker = "localhost"
TOPIC = "energie/+/messwerte"
ZEITSPALTE = "zeit"
verbindung = None

verbindungs_parameter = {
    "dbname": "energie",
    "user": "mqtt_bridge",
    "password": custom_secrets.password,
    "host": "localhost"
}

TABELLEN = {
    "waermepumpe": "waermepumpe",
    "zusatzheizung": "zusatzheizung",
}

SPALTEN = [
    "betriebsstunden",
    "spannung_l1n_v",
    "strom_l1_a",
    "wirkleistung_kw",
    "blindleistung_kvar",
    "scheinleistung_kva",
    "leistungsfaktor",
    "wirkenergie_kwh"
]

def db_verbinden():
    global verbindung
    verbindung = psycopg2.connect(**verbindungs_parameter)
    print("Mit PostgreSQL verbunden")

def on_connect(client, userdata, flags, reason_code, properties):
    print(f"MQTT verbunden: {reason_code}")
    if not reason_code.is_failure:
        client.subscribe(TOPIC, qos=1)   # wird bei jedem Reconnect erneuert
        print(f"Abonniert: {TOPIC}")

def on_disconnect(client, userdata, flags, reason_code, properties):
    print(f"MQTT getrennt: {reason_code}")

def on_message(client, userdata, msg):
    print("Message received:",datetime.datetime.now())
    
    teile = msg.topic.split("/")
    if len(teile) != 3 or teile[2] != "messwerte":
        return

    tabelle = TABELLEN.get(teile[1])
    if tabelle is None:
        print(f"Unbekannte Messstelle: {teile[1]}")
        return

    try:
        payload = json.loads(msg.payload.decode())
    except (UnicodeDecodeError, json.JSONDecodeError) as e:
        print(f"Ungültiger Payload auf {msg.topic}: {e}")
        return

    zeit = payload.get("zeit")
    if zeit is not None:
        zeitpunkt = datetime.datetime.fromtimestamp(zeit, tz=datetime.timezone.utc)
    else :
        zeitpunkt = datetime.datetime.now(datetime.timezone.utc)
        print(f"Kein Zeitstempel in {msg.topic}, Verwende Empfangszeit")

    spalten = [ZEITSPALTE] + SPALTEN

    query = sql.SQL("INSERT INTO {} ({}) VALUES ({}) ON CONFLICT ({}) DO NOTHING").format(
        sql.Identifier(tabelle),
        sql.SQL(", ").join(map(sql.Identifier, spalten)),
        sql.SQL(", ").join(sql.Placeholder() * len(spalten)),
        sql.Identifier(ZEITSPALTE)
        )

    werte = [zeitpunkt] + [payload.get(s) for s in SPALTEN]

    for versuch in range(2):   # bei Verbindungsverlust einmal neu verbinden
        try:
            if verbindung is None or verbindung.closed:
                db_verbinden()
            with verbindung.cursor() as cursor:
                cursor.execute(query, werte)
            verbindung.commit()
            return
        except psycopg2.OperationalError as e:
            print(f"DB-Verbindung verloren ({e}), neuer Versuch...")
            try:
                verbindung.close()
            except Exception:
                pass
        except Exception as e:
            verbindung.rollback()
            print(f"Fehler bei {msg.topic}: {e}")
            return   
