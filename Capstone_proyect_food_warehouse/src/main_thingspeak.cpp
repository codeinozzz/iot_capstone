// ========================================
// PROYECTO IoT - MONITOREO AMBIENTAL
// CÓDIGO COMPLETO: MQTT + ThingSpeak
// ========================================

#include <WiFi.h>
#include <PubSubClient.h>
#include <HTTPClient.h>
#include <DHT.h>
#include <ESP32Servo.h>

// Pines
#define DHT_PIN 15
#define BUZZER_PIN 13
#define LED_PIN 12
#define SERVO_PIN 14
#define BOTON1 25
#define BOTON2 26

// WiFi
const char* ssid = "Wokwi-GUEST";
const char* password = "";

// MQTT
const char* mqtt_server = "test.mosquitto.org";
WiFiClient espClient;
PubSubClient mqtt(espClient);

// ThingSpeak
const char* thingspeak_server = "http://api.thingspeak.com/update";
String apiKey = "0Z0HZGYIV5S54UHV";  

// Objetos
DHT dht(DHT_PIN, DHT22);
Servo servo;

// Variables
float temperatura = 0;
float humedad = 0;
unsigned long lastThingSpeak = 0;
unsigned long thingSpeakDelay = 15000; // 15 segundos
unsigned long lastSensorRead = 0;
unsigned long sensorReadDelay = 2000; // 2 segundos
int servoPosition = 0; // Posición actual del servo
bool servoMQTTControl = false; // Si el servo está bajo control MQTT
bool servoManualControl = false; // Si el servo está bajo control manual (botones)

// Variables para debouncing de botones
bool lastBoton1State = HIGH;
bool lastBoton2State = HIGH;
bool boton1Pressed = false;
bool boton2Pressed = false;
unsigned long lastBoton1Change = 0;
unsigned long lastBoton2Change = 0;
const unsigned long debounceDelay = 50; // 50ms para debouncing

// Callback MQTT
void callback(char* topic, byte* payload, unsigned int length) {
  String mensaje = "";
  for (int i = 0; i < length; i++) {
    mensaje += (char)payload[i];
  }

  Serial.println("========================================");
  Serial.print("Mensaje MQTT recibido en topic: ");
  Serial.println(topic);
  Serial.print("Contenido: ");
  Serial.println(mensaje);
  Serial.println("========================================");

  if (String(topic) == "almacen/servo") {
    if (mensaje == "ON") {
      servoMQTTControl = true;
      servoManualControl = false;
      servoPosition = 90;
      servo.write(90);
      Serial.println("Servo activado remotamente a 90°");
      mqtt.publish("almacen/respuesta", "Servo activado");
    } else if (mensaje == "OFF") {
      servoMQTTControl = true;
      servoManualControl = false;
      servoPosition = 0;
      servo.write(0);
      Serial.println("Servo desactivado remotamente a 0°");
      mqtt.publish("almacen/respuesta", "Servo desactivado");
    }
  }
}

void reconnectMQTT() {
  while (!mqtt.connected()) {
    Serial.print("Conectando MQTT...");
    if (mqtt.connect("ESP32-Almacen")) {
      Serial.println("Conectado");

      // Suscribirse al topic del servo
      if (mqtt.subscribe("almacen/servo")) {
        Serial.println("Suscrito a: almacen/servo");
      } else {
        Serial.println("Error al suscribirse a: almacen/servo");
      }
    } else {
      Serial.print("Fallo, rc=");
      Serial.print(mqtt.state());
      Serial.println(" Reintentando en 5 seg...");
      delay(5000);
    }
  }
}

void enviarThingSpeak(float temp, float hum) {
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    String url = String(thingspeak_server) + "?api_key=" + apiKey;
    url += "&field1=" + String(temp);
    url += "&field2=" + String(hum);
    
    http.begin(url);
    int httpCode = http.GET();

    if (httpCode > 0) {
      Serial.print("ThingSpeak enviado - Code: ");
      Serial.println(httpCode);
    }
    http.end();
  }
}

void setup() {
  Serial.begin(115200);
  Serial.println("\n=== SISTEMA IoT COMPLETO ===");
  
  pinMode(LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(BOTON1, INPUT_PULLUP);
  pinMode(BOTON2, INPUT_PULLUP);
  
  // Configurar servo con rangos PWM correctos (500-2400 us)
  servo.attach(SERVO_PIN, 500, 2400);
  servo.write(0);
  Serial.println("Servo inicializado en pin D14");
  Serial.println("  Rango PWM: 500-2400 microsegundos");
  Serial.println("  Posicion inicial: 0 grados");
  dht.begin();
  
  // WiFi
  Serial.print("Conectando WiFi...");
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi conectado");

  // MQTT
  mqtt.setServer(mqtt_server, 1883);
  mqtt.setCallback(callback);

  Serial.println("Sistema listo");
}

void loop() {
  // Mantener MQTT
  if (!mqtt.connected()) {
    reconnectMQTT();
  }
  mqtt.loop();

  // Leer sensor cada 2 segundos (sin bloquear)
  if ((millis() - lastSensorRead) >= sensorReadDelay) {
    lastSensorRead = millis();

    humedad = dht.readHumidity();
    temperatura = dht.readTemperature();

    if (!isnan(temperatura)) {
      // Mostrar en serial
      Serial.print(temperatura);
      Serial.print("°C Temperatura : ");
      Serial.print(humedad);
      Serial.println("% Humedad");

      // Publicar MQTT (cada lectura)
      mqtt.publish("almacen/temperatura", String(temperatura).c_str());
      mqtt.publish("almacen/humedad", String(humedad).c_str());

      // Enviar ThingSpeak (cada 15 seg)
      if ((millis() - lastThingSpeak) > thingSpeakDelay) {
        enviarThingSpeak(temperatura, humedad);
        lastThingSpeak = millis();
      }

      // Verificar alerta
      if (temperatura > 37.0) {
        Serial.println("ALERTA: Temperatura > 37°C");
        digitalWrite(LED_PIN, HIGH);
        tone(BUZZER_PIN, 2000);

        // Solo controlar servo si no está bajo control MQTT ni manual
        if (!servoMQTTControl && !servoManualControl) {
          servoPosition = 90;
          servo.write(90);
          Serial.println("Servo activado por temperatura alta");
        }
        mqtt.publish("almacen/alerta", "ALERTA: Temperatura superior a 37°C");
      } else {
        digitalWrite(LED_PIN, LOW);
        noTone(BUZZER_PIN);

        // Solo apagar servo si no está bajo control MQTT ni manual, y estaba activado por temperatura
        if (!servoMQTTControl && !servoManualControl && servoPosition == 90) {
          servoPosition = 0;
          servo.write(0);
          Serial.println("Servo desactivado - temperatura normal");
        }
      }
    }
  }

  // Leer botones con debouncing (sin delay bloqueante)
  bool boton1Reading = digitalRead(BOTON1);
  bool boton2Reading = digitalRead(BOTON2);

  // Botón 1 - Servo ON
  if (boton1Reading != lastBoton1State) {
    lastBoton1Change = millis();
  }

  if ((millis() - lastBoton1Change) > debounceDelay) {
    if (boton1Reading == LOW && !boton1Pressed) {
      servoMQTTControl = false; // Botón anula control MQTT
      servoManualControl = true; // Activar control manual
      servoPosition = 90;
      servo.write(90);
      Serial.println("Servo ON - Control Manual (Boton 1)");
      mqtt.publish("almacen/servo/estado", "Manual ON");
      boton1Pressed = true; // Marcar como presionado
    } else if (boton1Reading == HIGH) {
      boton1Pressed = false; // Resetear cuando se suelta
    }
  }
  lastBoton1State = boton1Reading;

  // Botón 2 - Servo OFF
  if (boton2Reading != lastBoton2State) {
    lastBoton2Change = millis();
  }

  if ((millis() - lastBoton2Change) > debounceDelay) {
    if (boton2Reading == LOW && !boton2Pressed) {
      servoMQTTControl = false; // Botón anula control MQTT
      servoManualControl = true; // Activar control manual
      servoPosition = 0;
      servo.write(0);
      Serial.println("Servo OFF - Control Manual (Boton 2)");
      mqtt.publish("almacen/servo/estado", "Manual OFF");
      boton2Pressed = true; // Marcar como presionado
    } else if (boton2Reading == HIGH) {
      boton2Pressed = false; // Resetear cuando se suelta
    }
  }
  lastBoton2State = boton2Reading;

  // Pequeño delay para no saturar el loop
  delay(10);
}