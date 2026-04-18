#include <WiFi.h>
#include <WebServer.h>
#include <ArduinoJson.h>
#include <Adafruit_BMP085.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

const char* ssid = "";
const char* password = "";

WebServer server(80);
Adafruit_BMP085 bmp;
LiquidCrystal_I2C lcd(0x27, 16, 2);

unsigned long lastRequestTime = 0;
const unsigned long minInterval = 2000; 

void handleSensor() {
  // Drukujemy w logach, że serwer dostał zapytanie (to potwierdza, że działa)
  Serial.println("Otrzymano zapytanie /sensor");

  // 1. Ochrona przed spamem (Rate Limiting - 429)
  if (millis() - lastRequestTime < minInterval) {
    server.send(429, "application/json", "{\"error\": \"Too many requests\"}");
    return;
  }
  lastRequestTime = millis();

  // 2. Odczyt danych
  float temp = bmp.readTemperature();
  float pressure = bmp.readPressure();

  // 3. Sprawdzenie czy sensor działa (Error Handling - 503)
  if (isnan(temp)) {
    server.send(503, "application/json", "{\"error\": \"Service Unavailable\"}");
    return;
  }

  // 4. Budowanie odpowiedzi JSON
  StaticJsonDocument<200> doc;
  doc["temperature"] = temp;
  doc["pressure"] = pressure;
  
  String output;
  serializeJson(doc, output);
  
  // Wyświetlanie na LCD
  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print("Temp: ");
  lcd.print(temp);
  
  server.send(200, "application/json", output);
}

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22); // SDA, SCL
  
  if (!bmp.begin()) {
    Serial.println("Błąd sensora!");
  }
  
  lcd.init();
  lcd.backlight();
  
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  
  server.on("/sensor", handleSensor);
  server.begin();
  Serial.println("\nSerwer gotowy!");
}

void loop() {
  server.handleClient();
}