#include <WiFi.h>
#include <HTTPClient.h>
#include <TinyGPSPlus.h>

// Pines del GPS
#define RXD2 16
#define TXD2 17

// Datos del hotspot
const char* ssid = "el nombre de tu red wifi";
const char* password = "tu contra de wifi";

// Backend Node.js
const char* serverUrl = "http://172.20.10.6:3000/location";

TinyGPSPlus gps;

unsigned long lastSent = 0;

void setup() {

  Serial.begin(115200);

  Serial.println("=== Iniciando GPS ===");

  // Inicializar GPS
  Serial2.begin(9600, SERIAL_8N1, RXD2, TXD2);

  // Conectar al WiFi
  Serial.println("Conectando al hotspot...");

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("¡WiFi conectado!");

  Serial.print("IP del ESP32: ");
  Serial.println(WiFi.localIP());

  Serial.println("Esperando señal GPS...");
}

void loop() {

  while (Serial2.available() > 0) {

    if (gps.encode(Serial2.read())) {

      if (gps.location.isValid()) {

        // Enviar cada 1 segundo
        if (millis() - lastSent >= 1000) {

          double latitude = gps.location.lat();
          double longitude = gps.location.lng();

          Serial.println();
          Serial.println("===== NUEVA UBICACIÓN =====");

          Serial.print("Latitud: ");
          Serial.println(latitude, 6);

          Serial.print("Longitud: ");
          Serial.println(longitude, 6);

          if (WiFi.status() == WL_CONNECTED) {

            HTTPClient http;

            http.begin(serverUrl);

            http.addHeader(
              "Content-Type",
              "application/json"
            );

            String json = "{";
            json += "\"latitude\":";
            json += String(latitude, 6);
            json += ",";
            json += "\"longitude\":";
            json += String(longitude, 6);
            json += "}";

            Serial.println("Enviando:");
            Serial.println(json);

            int httpResponseCode = http.POST(json);

            Serial.print("Código HTTP: ");
            Serial.println(httpResponseCode);

            if (httpResponseCode > 0) {

              String response = http.getString();

              Serial.println("Respuesta:");
              Serial.println(response);

            } else {

              Serial.print("Error al enviar: ");

              Serial.println(
                http.errorToString(
                  httpResponseCode
                )
              );
            }

            http.end();

          } else {

            Serial.println("WiFi desconectado.");
          }

          lastSent = millis();
        }

      } else {

        Serial.println("Sincronizando satélites...");
      }
    }
  }

  // Diagnóstico del GPS
  if (millis() > 5000 &&
      gps.charsProcessed() < 10) {

    Serial.println(
      "No se detectan datos del GPS."
    );

    delay(2000);
  }
}