#pragma once

// Copy this file to config.h. Never commit config.h.
#define WIFI_SSID "YOUR_WIFI_NAME"
#define WIFI_PASSWORD "YOUR_WIFI_PASSWORD"

// Copy the remote-write details from your Grafana Cloud instance.
#define GC_PROM_URL "YOUR_PROMETHEUS_HOST"
#define GC_PROM_PATH "/api/prom/push"
#define GC_PORT 443
#define GC_PROM_USER "YOUR_METRICS_INSTANCE_ID"
#define GC_PROM_PASS "YOUR_ACCESS_POLICY_TOKEN"

#define SAMPLE_INTERVAL_MS 60000UL
// GPIO 36 is the analog input used in the original ESP32 sketch.
// Check the pin and voltage limits for your exact board and sensor.
#define CO2_ADC_PIN 36
#define ENABLE_CO2_ADC true
// Enable only after calibrating the sensor and any voltage divider.
#define ENABLE_CO2_PPM false
#define CO2_PPM_PER_MV 0.0f
#define CO2_PPM_OFFSET 0.0f
