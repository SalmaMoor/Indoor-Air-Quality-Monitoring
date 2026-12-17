#include <Arduino.h>
#include <Wire.h>
#include <math.h>
#include <time.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BME680.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <PromLokiTransport.h>
#include <PrometheusArduino.h>
#include "config.h"
#include "certificates.h"

constexpr int SCREEN_WIDTH = 128;
constexpr int SCREEN_HEIGHT = 64;
constexpr int OLED_RESET = -1;
constexpr uint8_t OLED_ADDRESS = 0x3C;
constexpr unsigned long RETRY_INTERVAL_MS = 30000UL;

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
Adafruit_BME680 bme;
PromLokiTransport transport;
PromClient client(transport);

// Each sample is sent immediately. Labels identify this monitoring node.
const char *labels = "{job=\"indoor_air_quality\",device=\"esp32\"}";
TimeSeries tsTemp(1, "indoor_temperature_celsius", labels);
TimeSeries tsHumidity(1, "indoor_humidity_percent", labels);
TimeSeries tsPressure(1, "indoor_pressure_hectopascals", labels);
TimeSeries tsVoltage(1, "indoor_co2_sensor_millivolts", labels);
TimeSeries tsCO2(1, "indoor_co2_ppm", labels);
WriteRequest request(5, 2048);

bool displayReady = false;
bool sensorReady = false;
bool clientReady = false;
bool connectionAttempted = false;
unsigned long lastConnectionAttempt = 0;
unsigned long lastSample = 0;
bool sampled = false;

bool connectMetrics() {
  if (strlen(grafanaCert) == 0) {
    Serial.println("No CA certificate configured; cloud upload disabled.");
    return false;
  }
  transport.setUseTls(true);
  transport.setCerts(grafanaCert, strlen(grafanaCert));
  transport.setWifiSsid(WIFI_SSID);
  transport.setWifiPass(WIFI_PASSWORD);
  if (!transport.begin()) {
    Serial.println("Transport initialization failed.");
    return false;
  }
  client.setUrl(GC_PROM_URL);
  client.setPath(GC_PROM_PATH);
  client.setPort(GC_PORT);
  client.setUser(GC_PROM_USER);
  client.setPass(GC_PROM_PASS);
  if (!client.begin()) {
    Serial.println("Prometheus client initialization failed.");
    return false;
  }
  return true;
}

void resetSamples() {
  tsTemp.resetSamples();
  tsHumidity.resetSamples();
  tsPressure.resetSamples();
  tsVoltage.resetSamples();
  tsCO2.resetSamples();
}

void setup() {
  Serial.begin(115200);
  Wire.begin();
  displayReady = display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS);
  if (!displayReady) Serial.println("OLED initialization failed.");
  if (displayReady) {
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.display();
  }
  sensorReady = bme.begin();
  if (!sensorReady) Serial.println("BME680 not found; check I2C wiring.");
  request.addTimeSeries(tsTemp);
  request.addTimeSeries(tsHumidity);
  request.addTimeSeries(tsPressure);
  if (ENABLE_CO2_ADC) request.addTimeSeries(tsVoltage);
  if (ENABLE_CO2_ADC && ENABLE_CO2_PPM && CO2_PPM_PER_MV > 0) request.addTimeSeries(tsCO2);
}

void showReadings(float temperature, float humidity, float pressure,
                  int millivolts, float co2) {
  if (!displayReady) return;
  display.clearDisplay();
  display.setCursor(0, 0);
  display.print("Indoor air quality");
  display.setCursor(0, 12);
  display.print("Temp: "); display.print(temperature, 1); display.print(" C");
  display.setCursor(0, 24);
  display.print("RH: "); display.print(humidity, 1); display.print("%");
  display.setCursor(0, 36);
  display.print("P: "); display.print(pressure, 1); display.print(" hPa");
  display.setCursor(0, 48);
  if (ENABLE_CO2_ADC && ENABLE_CO2_PPM && isfinite(co2)) {
    display.print("CO2: "); display.print(co2, 0); display.print(" ppm");
  } else if (ENABLE_CO2_ADC) {
    display.print("ADC: "); display.print(millivolts); display.print(" mV");
  }
  display.display();
}

void sampleAndPublish() {
  if (!sensorReady) {
    sensorReady = bme.begin();
    if (!sensorReady) {
      Serial.println("BME680 unavailable; skipping sample.");
      return;
    }
  }
  if (!bme.performReading()) {
    Serial.println("BME680 measurement failed; skipping sample.");
    return;
  }
  float temperature = bme.temperature;
  float humidity = bme.humidity;
  float pressure = bme.pressure / 100.0f;
  if (!isfinite(temperature) || !isfinite(humidity) || !isfinite(pressure) ||
      humidity < 0 || humidity > 100 || pressure <= 0) {
    Serial.println("Invalid BME680 reading; skipping sample.");
    return;
  }
  int millivolts = ENABLE_CO2_ADC ? analogReadMilliVolts(CO2_ADC_PIN) : 0;
  float co2 = NAN;
  if (ENABLE_CO2_ADC && ENABLE_CO2_PPM && CO2_PPM_PER_MV > 0) {
    float estimate = CO2_PPM_PER_MV * millivolts + CO2_PPM_OFFSET;
    if (isfinite(estimate) && estimate > 0) co2 = estimate;
  }
  showReadings(temperature, humidity, pressure, millivolts, co2);
  Serial.printf("Temperature %.2f C, humidity %.2f %%, pressure %.2f hPa\n",
                temperature, humidity, pressure);
  if (ENABLE_CO2_ADC) Serial.printf("CO2 sensor input: %d mV\n", millivolts);
  if (!clientReady) return;

  // Remote Write needs Unix epoch milliseconds, not millis() since boot.
  int64_t timestamp = transport.getTimeMillis();
  if (timestamp < 1577836800000LL) {
    Serial.println("Clock not synchronized; skipping upload.");
    return;
  }
  resetSamples();
  bool ok = tsTemp.addSample(timestamp, temperature);
  ok = tsHumidity.addSample(timestamp, humidity) && ok;
  ok = tsPressure.addSample(timestamp, pressure) && ok;
  if (ENABLE_CO2_ADC) ok = tsVoltage.addSample(timestamp, millivolts) && ok;
  if (isfinite(co2)) ok = tsCO2.addSample(timestamp, co2) && ok;
  if (ok) {
    auto result = client.send(request);
    if (result != PromClient::SendResult::SUCCESS) {
      Serial.println("Remote write failed; reconnecting before next sample.");
      clientReady = false;
    }
  } else {
    Serial.println("Could not add a metric sample.");
  }
  resetSamples();
}

void loop() {
  unsigned long now = millis();
  if (!clientReady && (!connectionAttempted ||
      (unsigned long)(now - lastConnectionAttempt) >= RETRY_INTERVAL_MS)) {
    connectionAttempted = true;
    lastConnectionAttempt = now;
    clientReady = connectMetrics();
  }
  if (!sampled || (unsigned long)(now - lastSample) >= SAMPLE_INTERVAL_MS) {
    sampled = true;
    lastSample = now;
    sampleAndPublish();
  }
  delay(20);
}
