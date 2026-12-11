import db

db.db_verbinden()

client = db.mqttclient.Client(callback_api_version=db.mqttclient.CallbackAPIVersion.VERSION2, client_id=db.client_id)

client.on_connect = db.on_connect
client.on_disconnect = db.on_disconnect
client.on_message = db.on_message
client.reconnect_delay_set(min_delay=1, max_delay=120)

client.connect(db.broker, db.port,keepalive=60)
print("Warte auf MQTT-Nachrichten...")
client.loop_forever()