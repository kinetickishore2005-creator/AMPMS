
   //Medicinal Plant Monitoring System 🌿

#define BLYNK_TEMPLATE_ID "TMPL3sHq1Ji6P"
#define BLYNK_TEMPLATE_NAME "LKTECHGM"
#define BLYNK_AUTH_TOKEN "pBiRMIO6DGaSSO2NR6e-8bpws-NoWijp"


#include <ESP8266WiFi.h>
#include <BlynkSimpleEsp8266.h>
#include <DHT.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

char auth[] = BLYNK_AUTH_TOKEN;
char ssid[] = "gayu";
char pass[] = "12345678";

// ---------- Pin Configuration ----------
#define DHTPIN 2
#define DHTTYPE DHT11
#define SOILPIN A0
#define RELAY_PIN 12   // Heater
#define FAN_PIN 13     // Cooler
#define BUZZER_PIN 14  // Buzzer
#define SDA_PIN 4
#define SCL_PIN 5

// ---------- Objects ----------
DHT dht(DHTPIN, DHTTYPE);
LiquidCrystal_I2C lcd(0x27, 16, 2);
BlynkTimer timer;

// ---------- Thresholds ----------
float TEMP_HIGH = 34.0;   // Cooling starts at 34°C
float TEMP_LOW = 18.0;    // Heating starts below 18°C
float TEMP_HYST = 2.0;    // Hysteresis

float HUM_LOW = 30.0;
int SOIL_LOW = 35;
int SOIL_HYST = 5;

// ---------- Variables ----------
float temperature = 0, humidity = 0;
int soilPercent = 0;
bool heatingState = false;
bool coolingState = false;
bool alertState = false;
bool manualBuzzer = false;   // Manual buzzer control
unsigned long lastLCDUpdate = 0;
int lcdScreen = 0;

// ---------- Read Soil Moisture ----------
int readSoil() {
  int raw = analogRead(SOILPIN);
  int percent = map(raw, 1023, 250, 0, 100);
  percent = constrain(percent, 0, 100);
  return percent;
}

// ---------- Manual Buzzer Button (Blynk Button on V6) ----------
BLYNK_WRITE(V6) {
  int state = param.asInt();
  manualBuzzer = (state == 1);
  Serial.print("🔔 Manual Buzzer: ");
  Serial.println(manualBuzzer ? "ON" : "OFF");
}

// ---------- Read Sensors & Control ----------
void readSensors() {
  float t = dht.readTemperature();
  float h = dht.readHumidity();

  if (isnan(t) || isnan(h)) {
    Serial.println("⚠️ DHT Sensor Error");
    return;
  }

  temperature = t;
  humidity = h;
  soilPercent = readSoil();

  // ---- Cooling/Heating Control ----
  if (temperature >= TEMP_HIGH) {       // Cooling ON when ≥ 34°C
    coolingState = true;
    heatingState = false;
  } else if (temperature <= TEMP_HIGH - TEMP_HYST) {  // Cooling OFF when < 32°C
    coolingState = false;
  }

  if (temperature < TEMP_LOW - TEMP_HYST) {           // Heating ON below 16°C
    heatingState = true;
    coolingState = false;
  } else if (temperature > TEMP_LOW + TEMP_HYST) {    // Heating OFF above 20°C
    heatingState = false;
  }

  // ---- Alerts ----
  bool tempAlert = (temperature > TEMP_HIGH + 2) || (temperature < TEMP_LOW - 2);
  bool soilAlert = soilPercent < (SOIL_LOW - SOIL_HYST);
  bool humAlert = humidity < HUM_LOW;
  alertState = tempAlert || soilAlert || humAlert;

  // ---- Actuators ----
  digitalWrite(RELAY_PIN, heatingState ? HIGH : LOW);
  digitalWrite(FAN_PIN, coolingState ? HIGH : LOW);

  if (manualBuzzer)
    digitalWrite(BUZZER_PIN, HIGH);
  else
    digitalWrite(BUZZER_PIN, alertState ? HIGH : LOW);

  // ---- Serial Monitor (with Emojis) ----
  Serial.print("🌡 Temp: "); Serial.print(temperature);
  Serial.print("°C | 💧 Hum: "); Serial.print(humidity);
  Serial.print("% | 🌱 Soil: "); Serial.print(soilPercent);
  Serial.print("% | 🔥 Heat: "); Serial.print(heatingState);
  Serial.print(" | ❄️ Cool: "); Serial.print(coolingState);
  Serial.print(" | 🚨 Alert: "); Serial.print(alertState);
  Serial.print(" | 🔔 Buzzer: "); Serial.println(manualBuzzer ? "Manual ON" : (alertState ? "Auto ON" : "OFF"));

  // ---- Send to Blynk ----
  Blynk.virtualWrite(V0, temperature);
  Blynk.virtualWrite(V1, humidity);
  Blynk.virtualWrite(V2, soilPercent);
  Blynk.virtualWrite(V3, heatingState);
  Blynk.virtualWrite(V4, coolingState);
  Blynk.virtualWrite(V5, alertState);
}

// ---------- LCD Display Rotation (Text Only) ----------
void updateLCD() {
  unsigned long now = millis();
  if (now - lastLCDUpdate < 3000) return;
  lastLCDUpdate = now;

  lcd.clear();
  lcd.setCursor(0, 0);

  switch (lcdScreen) {
    case 0:
      lcd.print("Temp: ");
      lcd.print(temperature, 1);
      lcd.print(" C");
      lcd.setCursor(0, 1);
      lcd.print("Hum: ");
      lcd.print(humidity, 0);
      lcd.print(" %");
      break;

    case 1:
      lcd.print("Soil Moisture:");
      lcd.setCursor(0, 1);
      lcd.print(soilPercent);
      lcd.print(" %");
      break;

    case 2:
      lcd.print("System Status:");
      lcd.setCursor(0, 1);
      if (heatingState) lcd.print("Heating ON");
      else if (coolingState) lcd.print("Cooling ON");
      else lcd.print("Stable");
      break;

    case 3:
      lcd.print("Buzzer Status:");
      lcd.setCursor(0, 1);
      if (manualBuzzer) lcd.print("Manual ON");
      else if (alertState) lcd.print("Auto ON");
      else lcd.print("OFF");
      break;
  }
  lcdScreen = (lcdScreen + 1) % 4;
}

// ---------- Setup ----------
void setup() {
  Serial.begin(115200);
  dht.begin();
  Wire.begin(SDA_PIN, SCL_PIN);
  lcd.init();
  lcd.backlight();

  pinMode(RELAY_PIN, OUTPUT);
  pinMode(FAN_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, LOW);
  digitalWrite(FAN_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);

  lcd.setCursor(0, 0);
  lcd.print("Medicinal Plant");
  lcd.setCursor(0, 1);
  lcd.print("Connecting WiFi...");
  Serial.print("Connecting to WiFi");

  Blynk.begin(auth, ssid, pass);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\n✅ WiFi connected");
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());
  lcd.clear();
  lcd.print("System Ready");
  lcd.setCursor(0, 1);
  lcd.print("Monitoring...");

  timer.setInterval(6000L, readSensors);
  timer.setInterval(2000L, updateLCD);
}

// ---------- Loop ----------
void loop() {
  Blynk.run();
  timer.run();
}
