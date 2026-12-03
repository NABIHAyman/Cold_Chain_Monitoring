#include <ESP8266WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>

#define DHTPIN D2
#define DHTTYPE DHT11
#define LED_PIN LED_BUILTIN  // LED intégrée sur le NodeMCU (logique inversée : LOW = allumée)

const char* WIFI_SSID = "OnePlus";
const char* WIFI_PASSWORD = "1234567890";
const char* MQTT_SERVER = "10.159.254.187";

const char* TOPIC_DHT = "sensors/esp8266-001/dht11";
const char* TOPIC_LED = "devices/esp8266-001/cmd/led";

DHT dht(DHTPIN, DHTTYPE);
WiFiClient espClient;
PubSubClient client(espClient);
unsigned long lastMsg = 0;

void callback(char* topic, byte* payload, unsigned int length) {
  String message = "";
  for (unsigned int i = 0; i < length; i++) {
    message += (char)payload[i];
  }
  Serial.println("Commande recue [" + String(topic) + "] : " + message);

  if (String(topic) == TOPIC_LED) {
    if (message == "ON") {
      digitalWrite(LED_PIN, LOW);   // Allume la LED intégrée
    } else if (message == "OFF") {
      digitalWrite(LED_PIN, HIGH);  // Éteint la LED intégrée
    }
  }
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("Connexion MQTT...");
    if (client.connect("esp8266-001")) {
      Serial.println("connecte !");
      client.subscribe(TOPIC_LED);
    } else {
      Serial.print("echec, rc=");
      Serial.print(client.state());
      Serial.println(" nouvelle tentative dans 3s");
      delay(3000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, HIGH);  // Éteinte au démarrage
  dht.begin();

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWi-Fi connecte : " + WiFi.localIP().toString());

  client.setServer(MQTT_SERVER, 1883);
  client.setCallback(callback);
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  if (millis() - lastMsg > 10000) {
    lastMsg = millis();
    float t = dht.readTemperature();
    float h = dht.readHumidity();

    if (isnan(t) || isnan(h)) {
      Serial.println("Erreur lecture DHT11");
      return;
    }

    String json = "{\"temperature\":" + String(t, 1) + ",\"humidity\":" + String(h, 1) + "}";
    client.publish(TOPIC_DHT, json.c_str());
    Serial.println("Publie : " + json);
  }
}