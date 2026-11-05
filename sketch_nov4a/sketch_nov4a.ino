// Bibliothèque pour piloter la puce Wi-Fi de l'ESP8266
#include <ESP8266WiFi.h>
// Bibliothèque pour forger et envoyer des requêtes HTTP (GET, POST)
#include <ESP8266HTTPClient.h>
// Objet client réseau de bas niveau requis par HTTPClient
#include <WiFiClient.h>
// Bibliothèque pour communiquer avec le bus propriétaire du capteur DHT
#include <DHT.h>
 
// On définit le matériel : Broche D1 (GPIO16) et modèle DHT11
#define DHTPIN D1
#define DHTTYPE DHT11

// Instanciation de l'objet capteur
DHT dht(DHTPIN, DHTTYPE);
 
// Vos identifiants réseau. 
// Astuce de survie : Le réseau du téléphone (partage de connexion 2.4 GHz) 
// est le plus fiable en salle de TP pour contourner les pare-feu de l'école.
const char* WIFI_SSID = "OnePlus";
const char* WIFI_PASSWORD = "1234567890";

// L'URL cible. 
// L'ESP8266 ne connaît pas "127.0.0.1" (qui bouclerait sur lui-même). 
// Il a besoin de l'adresse réseau externe de ton PC (via ipconfig).
const char* SERVER_URL = "http://10.241.38.187:8000/post/";
 
void setup() {
  // Ouvre le canal de communication série avec l'ordinateur pour le débogage (115200 bauds)
  Serial.begin(115200);

  // Allume le capteur
  dht.begin();

  // Démarre la puce Wi-Fi en mode Station (il se connecte à un routeur existant)
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connexion Wi-Fi");

  // Boucle d'attente tant que le routeur ne lui a pas attribué d'IP (WL_CONNECTED)
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWi-Fi connecte");

  // Affiche l'adresse IP locale de la carte ESP8266 (différente de celle du PC)
  Serial.println(WiFi.localIP());
}
 
void loop() {
  // Lecture des grandeurs physiques (bloque le processeur pendant ~250ms)
  float temperature = dht.readTemperature();
  float humidity = dht.readHumidity();
 
  // Sécurité matérielle : "isnan" (Is Not A Number). 
  // Si le fil de DATA se débranche, le capteur renvoie NaN. 
  // Si on envoyait ça à Django, notre API planterait avec une erreur HTTP 400.
  if (isnan(temperature) || isnan(humidity)) {
    Serial.println("Erreur lecture DHT11");
    // On attend 5 secondes avant de retenter
    delay(5000);
    return; // Stoppe l'exécution de ce tour de boucle et recommence au début de loop()
  }
 
  // C'est ici qu'on forge le format JSON exigé par notre Sérialiseur Django.
  // Le "\” est un caractère d'échappement pour écrire des guillemets dans une chaîne C++.
  // String(temperature, 1) arrondit à 1 chiffre après la virgule.
  // Résultat forgé : {"temperature":24.5,"humidity":51.0}
  String json = "{\"temperature\":" + String(temperature, 1)
              + ",\"humidity\":" + String(humidity, 1) + "}";
  Serial.println("JSON envoye : " + json);
 
  // Vérification de sécurité avant d'utiliser le réseau : le Wi-Fi est-il toujours là ?
  if (WiFi.status() == WL_CONNECTED) {
    WiFiClient client;
    HTTPClient http;

    // On initialise la cible HTTP
    http.begin(client, SERVER_URL);

    // IMPORTANT : On prévient le serveur Django que le corps du message est du JSON.
    // Sans ça, DRF renverrait l'Erreur 415 (Unsupported Media Type).
    http.addHeader("Content-Type", "application/json");

    // L'action fatidique : l'envoi du POST. 
    // La fonction bloque jusqu'à recevoir la réponse du serveur (ou timeout).
    // Elle renvoie le code d'état HTTP (ex: 201 pour succès, 400 pour rejet, -1 si le serveur est mort).
    int httpCode = http.POST(json);
    Serial.print("Code HTTP : ");
    Serial.println(httpCode);

    // Si le code est strictement positif, le serveur a répondu (même pour dire non).
    if (httpCode > 0) {
      // On lit le corps de la réponse de Django (ici, le JSON créé avec l'ID et la date)
      Serial.println("Reponse : " + http.getString());
    } else {
      // Si négatif (-1, -11...), c'est un échec réseau (pare-feu, IP fausse, serveur éteint).
      // errorToString traduit le code d'erreur C++ en texte lisible (ex: "Connection refused").
      Serial.println("Erreur connexion : " + http.errorToString(httpCode));
    }

    // Libération de la mémoire de la puce Wi-Fi pour la prochaine requête
    http.end();
  } else {
    Serial.println("Wi-Fi deconnecte");
  }
  // Attente de 10 secondes (spécification stricte du TP) avant la prochaine mesure
  delay(10000); // Une mesure toutes les 10 secondes, test final : 1000200
}