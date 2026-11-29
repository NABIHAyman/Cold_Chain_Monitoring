from .models import Dht11
from .serializers import DHT11serialize
from rest_framework.decorators import api_view
from rest_framework import generics
from rest_framework.response import Response
from django.core.mail import send_mail      # TP Alertes : envoi du mail (réglages Gmail dans settings.py)
from django.conf import settings            # pour lire EMAIL_HOST_USER, TELEGRAM_TOKEN, TELEGRAM_CHAT_ID
import telebot                              # pip install pyTelegramBotAPI


@api_view(["GET"])                      # cette vue n'accepte que GET (un POST ici donne 405)
def Dlist(request):
    all_data = Dht11.objects.all()                        # toutes les mesures de la base
    data = DHT11serialize(all_data, many=True).data       # liste d'objets -> liste JSON
    return Response({"data": data})                       # {"data": [ {...}, {...} ]}


class Dhtviews(generics.CreateAPIView):  # POST -> validation -> enregistrement -> 201
    queryset = Dht11.objects.all()
    serializer_class = DHT11serialize

    # Seul ajout du TP Alertes : appelée par CreateAPIView juste avant de répondre 201
    def perform_create(self, serializer):
        data = serializer.save()            # enregistre la mesure reçue et renvoie l'objet Dht11
        temperature = data.temperature      # le champ du modèle s'appelle bien « temperature »

        if temperature > 25:                # strictement supérieur : 25 °C ne déclenche rien
            message = f"Alerte ! Temperature = {temperature} °C"

            # 1) le mail (si Gmail échoue, une erreur est levée et Telegram n'est pas exécuté)
            send_mail(
                subject="Alerte Temperature",
                message=message,
                from_email=settings.EMAIL_HOST_USER,
                recipient_list=["fatimazahrash17@gmail.com", "nabih.ayman.ai@gmail.com"],
                fail_silently=False,
            )

            # 2) le message Telegram
            bot = telebot.TeleBot(settings.TELEGRAM_TOKEN)
            bot.send_message(settings.TELEGRAM_CHAT_ID, message)
