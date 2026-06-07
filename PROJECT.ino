#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>
#include <WiFi.h>
#include <WebServer.h>

// ---------------- WiFi ----------------
const char* ssid = "Galaxy A35 5G B3B6";
const char* password = "6njcivpi9p54ear";

WebServer server(80);

// ---------------- LCD ----------------
LiquidCrystal_I2C lcd(0x27, 16, 2);

// ---------------- DHT11 ----------------
#define DHTPIN 4
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

// ---------------- Pins ----------------
#define SOIL_PIN 34
#define TRIG_PIN 23
#define ECHO_PIN 18
#define RELAY_PIN 5
#define BUZZER_PIN 19

// ---------------- Relay Logic ----------------
const bool RELAY_ACTIVE_LOW = true;

// ---------------- Calibration ----------------
int DRY_VALUE = 3800;
int WET_VALUE = 1500;

// ---------------- Thresholds ----------------
const int DRY_THRESHOLD = 35;
const int WET_THRESHOLD = 60;

// ---------------- State ----------------
bool pumpState = false;

// ---------------- Pump Control ----------------
void setPump(bool turnOn) {
  pumpState = turnOn;

  if (RELAY_ACTIVE_LOW) {
    digitalWrite(RELAY_PIN, turnOn ? LOW : HIGH);
  } else {
    digitalWrite(RELAY_PIN, turnOn ? HIGH : LOW);
  }
}

// ---------------- Soil Read ----------------
int readSoil() {
  int sum = 0;

  for (int i = 0; i < 10; i++) {
    sum += analogRead(SOIL_PIN);
    delay(5);
  }

  return sum / 10;
}

// ---------------- Ultrasonic ----------------
float getDistance() {

  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);

  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 30000);

  if (duration == 0)
    return 999;

  return duration * 0.0343 / 2.0;
}

// ---------------- Dashboard ----------------
void handleRoot() {

  int soilRaw = readSoil();

  int soilPercent = map(
    soilRaw,
    DRY_VALUE,
    WET_VALUE,
    0,
    100);

  soilPercent = constrain(soilPercent, 0, 100);

  float temp = dht.readTemperature();
  float hum = dht.readHumidity();

  if (isnan(temp)) temp = 0;
  if (isnan(hum)) hum = 0;

  float distance = getDistance();

  int waterLevel = map(distance, 10, 2, 0, 100);
  waterLevel = constrain(waterLevel, 0, 100);

  String page = R"====(
<!DOCTYPE html>
<html>
<head>

<meta name="viewport" content="width=device-width, initial-scale=1">
<meta http-equiv="refresh" content="2">
<meta charset="UTF-8">

<title>Smart Plant Monitor</title>

<style>

body{
    font-family: Arial, sans-serif;
    background: #e8f5e9;
    margin: 0;
    padding: 20px;
    text-align: center;
}

h1{
    color: #2e7d32;
    margin-bottom: 25px;
}

.container{
    max-width: 500px;
    margin: auto;
}

.card{
    background: white;
    margin: 12px;
    padding: 18px;
    border-radius: 15px;
    box-shadow: 0px 4px 10px rgba(0,0,0,0.15);
}

.label{
    font-size: 16px;
    color: #666;
}

.value{
    font-size: 32px;
    font-weight: bold;
    color: #1b5e20;
}

.status-on{
    color: green;
    font-weight: bold;
}

.status-off{
    color: red;
    font-weight: bold;
}

.footer{
    margin-top: 20px;
    font-size: 12px;
    color: gray;
}

</style>

</head>

<body>

<h1>🌱 Smart Plant Monitor</h1>

<div class="container">
)====";

  page += "<div class='card'><div class='label'>Soil Moisture</div><div class='value'>" + String(soilPercent) + "%</div></div>";

  page += "<div class='card'><div class='label'>Temperature</div><div class='value'>" + String(temp,1) + " °C</div></div>";

  page += "<div class='card'><div class='label'>Humidity</div><div class='value'>" + String(hum,1) + " %</div></div>";

  page += "<div class='card'><div class='label'>Water Tank Level</div><div class='value'>" + String(waterLevel) + "%</div></div>";

  page += "<div class='card'><div class='label'>Pump Status</div><div class='value'>";

  if (pumpState)
    page += "<span class='status-on'>ON</span>";
  else
    page += "<span class='status-off'>OFF</span>";

  page += "</div></div>";

  page += R"====(
</div>

<div class="footer">
ESP32 Smart Plant Monitoring System
</div>

</body>
</html>
)====";

  server.send(200, "text/html", page);
}
// ---------------- Setup ----------------
void setup() {

  Serial.begin(115200);

  if (RELAY_ACTIVE_LOW)
    digitalWrite(RELAY_PIN, HIGH);
  else
    digitalWrite(RELAY_PIN, LOW);

  pinMode(RELAY_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  setPump(false);

  dht.begin();

  Wire.begin(21, 22);

  lcd.init();
  lcd.backlight();

  lcd.print("System Start");
  delay(2000);

  lcd.clear();
  lcd.print("Connecting WiFi");

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("WiFi Connected");

  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());

  lcd.clear();
  lcd.print("WiFi Connected");
  delay(2000);

  server.on("/", handleRoot);
  server.begin();

  lcd.clear();
}

// ---------------- Loop ----------------
void loop() {

  server.handleClient();

  // Soil
  int soilRaw = readSoil();

  int soilPercent = map(
    soilRaw,
    DRY_VALUE,
    WET_VALUE,
    0,
    100);

  soilPercent = constrain(soilPercent, 0, 100);

  // DHT11
  float temp = dht.readTemperature();
  float hum = dht.readHumidity();

  if (isnan(temp) || isnan(hum)) {
    temp = 0;
    hum = 0;
  }

  // Water Level
  float distance = getDistance();

  int waterLevel = map(distance, 10, 2, 0, 100);
  waterLevel = constrain(waterLevel, 0, 100);

  // Pump Logic
  if (waterLevel < 20) {

    setPump(false);

  } else {

    if (soilPercent < DRY_THRESHOLD) {
      setPump(true);
    }
    else if (soilPercent >= WET_THRESHOLD) {
      setPump(false);
    }
  }

  // Buzzer
  if (waterLevel < 20)
    tone(BUZZER_PIN, 1000);
  else
    noTone(BUZZER_PIN);

  // Serial Monitor
  Serial.println("-----");
  Serial.print("Soil: ");
  Serial.println(soilPercent);

  Serial.print("Temp: ");
  Serial.println(temp);

  Serial.print("Humidity: ");
  Serial.println(hum);

  Serial.print("Water: ");
  Serial.println(waterLevel);

  Serial.print("Pump: ");
  Serial.println(pumpState ? "ON" : "OFF");

  // LCD
  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print("S:");
  lcd.print(soilPercent);
  lcd.print("% T:");
  lcd.print((int)temp);

  lcd.setCursor(0, 1);
  lcd.print("W:");
  lcd.print(waterLevel);
  lcd.print("% P:");
  lcd.print(pumpState ? "ON" : "OFF");

  delay(2000);
}