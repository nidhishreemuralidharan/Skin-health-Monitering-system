#define BLYNK_TEMPLATE_ID "TMPL30BM4eEfu"
#define BLYNK_TEMPLATE_NAME "IoT integrated Skin health Monitoring"
#define BLYNK_AUTH_TOKEN "5NnzBCMR2ddxGB3lghHWZHdlP4S43UrN"

#include <Wire.h>
#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <DHT.h>

// ======= Hardware Pins and Config =======
#define DHTPIN 4
#define DHTTYPE DHT22
#define UV_PIN 32

#define FDC2112_ADDR 0x2A
#define DATA_CH0_REG 0x00
#define CONFIG_REG   0x1A

const int raw_dry = 8;
const int raw_wet = 4;

char ssid[] = "Nidhishree's Galaxy M14 5G";
char pass[] = "murpranid";

DHT dht(DHTPIN, DHTTYPE);
BlynkTimer timer;

void sendSensorData() {
  // ----- Skin moisture sensor -----
  uint16_t raw_val = readFDCData(DATA_CH0_REG);
  float moisturePercent = float(raw_dry - raw_val) / float(raw_dry - raw_wet) * (46.0 - 33.0) + 33.0;
  moisturePercent = constrain(moisturePercent, 0, 100);

  // ----- DHT22 -----
  float humidity = dht.readHumidity();
  float temperature = dht.readTemperature();

  // ----- UV analog to UV Index -----
  int uvRaw = analogRead(UV_PIN);
  int uvIndex = getUvIndex(uvRaw);
  String uvStatus;
  if (uvIndex <= 2) {
    uvStatus = "Low UV risk. Safe for most.";
  } else if (uvIndex <= 5) {
    uvStatus = "Moderate UV. Take care if outdoors.";
  } else if (uvIndex <= 7) {
    uvStatus = "High UV! Use protection, stay in shade.";
  } else if (uvIndex <= 10) {
    uvStatus = "Very high UV! Avoid peak sun, cover up.";
  } else {
    uvStatus = "Extreme UV! Stay indoors, maximum protection needed.";
  }

Blynk.virtualWrite(V5, uvStatus);  // Sends the comment to dashboard


  // --- Moisture comment logic ---
  String skinStatus;
  if (moisturePercent <= 33) {
    skinStatus = "Very dry skin";
  } else if (moisturePercent <= 37) {
    skinStatus = "Dry skin";
  } else if (moisturePercent <= 42) {
    skinStatus = "Normal skin";
  } else if (moisturePercent <= 46) {
    skinStatus = "Ideal skin moisture";
  } else {
    skinStatus = "Oily skin/over-moisturized";
  }

  // --- Send data to Blynk dashboard ---
  Blynk.virtualWrite(V0, temperature);
  Blynk.virtualWrite(V1, humidity);
  Blynk.virtualWrite(V2, uvIndex);
  Blynk.virtualWrite(V3, moisturePercent);
  Blynk.virtualWrite(V4, skinStatus); // Send comment to dashboard

  // Serial debugging
  Serial.print("T:"); Serial.print(temperature);
  Serial.print(" H:"); Serial.print(humidity);
  Serial.print(" UV:"); Serial.print(uvIndex);
  Serial.print(" M:"); Serial.print(moisturePercent);
  Serial.print(" | Status: "); Serial.println(skinStatus);
}

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);
  dht.begin();
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);

  // Minimal sensor config for FDC2112
  Wire.beginTransmission(FDC2112_ADDR);
  Wire.write(CONFIG_REG);
  Wire.write(0x01);
  Wire.endTransmission();

  timer.setInterval(2000L, sendSensorData); // Calls sendSensorData() every 2s
}

void loop() {
  Blynk.run();
  timer.run();
}

uint16_t readFDCData(uint8_t reg) {
  Wire.beginTransmission(FDC2112_ADDR);
  Wire.write(reg);
  Wire.endTransmission(false);
  Wire.requestFrom(FDC2112_ADDR, (uint8_t)2);

  uint16_t value = 0;
  if (Wire.available() == 2) {
    value = Wire.read() << 8;
    value |= Wire.read();
  }
  return value;
}

int getUvIndex(int uvRaw) {
  if      (uvRaw < 10)   return 0;
  else if (uvRaw < 45)   return 1;
  else if (uvRaw < 65)   return 2;
  else if (uvRaw < 83)   return 3;
  else if (uvRaw < 103)  return 4;
  else if (uvRaw < 124)  return 5;
  else if (uvRaw < 142)  return 6;
  else if (uvRaw < 162)  return 7;
  else if (uvRaw < 180)  return 8;
  else if (uvRaw < 200)  return 9;
  else if (uvRaw < 221)  return 10;
  else                   return 11;
}





