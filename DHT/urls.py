from django.urls import path
from .api import Dlist, Dhtviews
from .views import dashboard, led_control

urlpatterns = [
    path("list/", Dlist, name="dht-list"),
    path("post/", Dhtviews.as_view(), name="dht-create"),
    path("dashboard/", dashboard, name="dht-dashboard"),
    path("led/", led_control, name="led-control"),
]