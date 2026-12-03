import json
import paho.mqtt.client as mqtt
from django.core.management.base import BaseCommand
from DHT.models import Dht11

BROKER = "127.0.0.1"
PORT = 1883
TOPIC = "sensors/+/dht11"


class Command(BaseCommand):
    help = "Écoute les mesures DHT11 sur MQTT et les enregistre en base"

    def handle(self, *args, **options):
        def on_connect(client, userdata, flags, reason_code, properties):
            print("MQTT connecté")
            client.subscribe(TOPIC)

        def on_message(client, userdata, msg):
            try:
                payload = json.loads(msg.payload.decode("utf-8"))
                temp = payload["temperature"]
                hum = payload["humidity"]
                Dht11.objects.create(temperature=temp, humidity=hum)
                print(f"[{msg.topic}] Enregistré : T={temp} °C, H={hum} %")
            except Exception as e:
                print(f"Erreur message ({msg.topic}) : {e}")

        client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2)
        client.on_connect = on_connect
        client.on_message = on_message
        client.connect(BROKER, PORT, 60)
        client.loop_forever()