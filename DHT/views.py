import json
import paho.mqtt.publish as publish
from django.http import JsonResponse
from django.shortcuts import render
from django.views.decorators.csrf import csrf_exempt

BROKER = "127.0.0.1"
LED_TOPIC = "devices/esp8266-001/cmd/led"


def dashboard(request):
    return render(request, "DHT/dashboard.html")


@csrf_exempt
def led_control(request):
    if request.method == "POST":
        body = json.loads(request.body.decode("utf-8"))
        state = body.get("state", "").upper()
        if state in ("ON", "OFF"):
            publish.single(LED_TOPIC, payload=state, hostname=BROKER, port=1883)
            return JsonResponse({"status": "ok", "led": state})
    return JsonResponse({"error": "Invalid request"}, status=400)