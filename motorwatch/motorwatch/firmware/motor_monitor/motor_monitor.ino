// MotorWatch ESP32 firmware (Arduino IDE)
// Libraries: Adafruit MPU6050, Adafruit Unified Sensor, OneWire, DallasTemperature
#include <WiFi.h>
#include <HTTPClient.h>
#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include "secrets.h"

const int PIN_DS18B20 = 4;
const int PIN_CURRENT = 34;           // analog input of the AC current sensor
const bool CURRENT_SENSOR_INSTALLED = false;
// Amps per volt at the ADC for YOUR sensor and burden resistor.
// Leave 0 until calibrated against a reference meter: current is then sent as null.
const float CURRENT_A_PER_VOLT = 0.0;
const unsigned long SEND_INTERVAL_MS = 2000;
const int VIB_SAMPLES = 200;

Adafruit_MPU6050 mpu;
OneWire oneWire(PIN_DS18B20);
DallasTemperature ds18(&oneWire);
bool mpuOk = false;
unsigned long lastSend = 0;

void connectWifi() {
  if (WiFi.status() == WL_CONNECTED) return;
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  unsigned long t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 10000) delay(250);
}

// Appends "key":value, or null when the reading is unavailable (never invents data)
void addField(String &s, const char *key, float v, bool valid) {
  if (s.length() > 1) s += ",";
  s += "\"" + String(key) + "\":";
  s += valid ? String(v, 3) : "null";
}

void setup() {
  Serial.begin(115200);
  ds18.begin();
  mpuOk = mpu.begin();
  if (mpuOk) mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
  analogReadResolution(12);
  connectWifi();
}

void loop() {
  if (millis() - lastSend < SEND_INTERVAL_MS) return;
  lastSend = millis();

  float tempC = NAN, vib = NAN, gyro = NAN, amps = NAN;

  ds18.requestTemperatures();
  float t = ds18.getTempCByIndex(0);
  if (t != DEVICE_DISCONNECTED_C) tempC = t;

  if (mpuOk) {
    // Vibration = RMS of the acceleration magnitude around its mean (m/s^2)
    float mags[VIB_SAMPLES], mean = 0, gsum = 0;
    for (int i = 0; i < VIB_SAMPLES; i++) {
      sensors_event_t a, g, tp;
      mpu.getEvent(&a, &g, &tp);
      mags[i] = sqrt(a.acceleration.x * a.acceleration.x + a.acceleration.y * a.acceleration.y + a.acceleration.z * a.acceleration.z);
      gsum += sqrt(g.gyro.x * g.gyro.x + g.gyro.y * g.gyro.y + g.gyro.z * g.gyro.z);
      mean += mags[i];
      delay(2);
    }
    mean /= VIB_SAMPLES;
    float sq = 0;
    for (int i = 0; i < VIB_SAMPLES; i++) sq += (mags[i] - mean) * (mags[i] - mean);
    vib = sqrt(sq / VIB_SAMPLES);
    gyro = gsum / VIB_SAMPLES;  // rad/s
  }

  if (CURRENT_SENSOR_INSTALLED && CURRENT_A_PER_VOLT > 0) {
    // RMS of the AC component read on the ADC
    double sum = 0, sq = 0;
    const int N = 1000;
    float v[N];
    for (int i = 0; i < N; i++) { v[i] = analogReadMilliVolts(PIN_CURRENT) / 1000.0; sum += v[i]; delayMicroseconds(200); }
    double mean = sum / N;
    for (int i = 0; i < N; i++) sq += (v[i] - mean) * (v[i] - mean);
    amps = sqrt(sq / N) * CURRENT_A_PER_VOLT;
  }

  String body = "{";
  addField(body, "temp_c", tempC, !isnan(tempC));
  addField(body, "vib_ms2", vib, !isnan(vib));
  addField(body, "gyro_rads", gyro, !isnan(gyro));
  addField(body, "current_a", amps, !isnan(amps));
  body += "}";

  connectWifi();
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    http.begin(SERVER_URL);
    http.addHeader("Content-Type", "application/json");
    int code = http.POST(body);
    Serial.printf("POST %d %s\n", code, body.c_str());
    http.end();
  } else {
    Serial.println("Wi-Fi unavailable, reading skipped");
  }
}
