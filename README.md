# IIoT Indoor Air Quality Monitoring with ESP32 and Arduino

An Industrial Internet of Things (IIoT) course prototype for indoor environmental monitoring. An ESP32 runs an Arduino-framework C++ sketch, reads sensors, displays values on an OLED and can send time-series metrics to a Prometheus Remote Write endpoint for Grafana dashboards.

The demonstrated installation is an indoor prototype. Industrial deployment would require additional validation, security and reliability engineering.

## Technologies

- ESP32 and Arduino framework (C++ sketch)
- BME680 for temperature, humidity and pressure
- SSD1306 OLED display
- Optional analog CO₂ sensor input
- PrometheusArduino, PromLokiTransport and Grafana Cloud

The current sketch does not measure particulate matter. CO₂ ppm is disabled by default until a sensor-specific calibration is configured.

## Demonstration

[Watch the original project demo](demo/demo-01.mp4)

### Local OLED

![OLED readings](docs/oled-readings.png)

![OLED during preheating](docs/oled-preheating.png)

### Computer dashboard

![Original computer dashboard](docs/computer-dashboard.png)

### Web and mobile views from the team presentation

![Web dashboard](docs/slide-13/web-dashboard.png)

![Web widget](docs/slide-13/web-widget.png)

![Mobile dashboard](docs/slide-13/mobile-dashboard.png)

![OLED photo from slide 13](docs/slide-13/oled-photo.png)

The photos, dashboards and video document the original team project. They may show metrics or settings different from the revised firmware.

## Setup

1. Install Arduino IDE and the ESP32 board package.
2. Install Adafruit BME680, Adafruit SSD1306, Adafruit GFX and Adafruit Unified Sensor. Install [PrometheusArduino](https://github.com/grafana/prometheus-arduino) and its required dependencies, including PromLokiTransport and SnappyProto, following upstream instructions for ESP32.
3. In `firmware/IndoorAirQualityMonitor/`, copy `config.example.h` to `config.h` and `certificates.example.h` to `certificates.h`.
4. Enter your Wi-Fi details and Grafana Cloud Prometheus Remote Write host, path, instance ID and token. Insert the trusted CA certificate chain for your endpoint in the PEM string. The empty example certificate disables cloud uploads.
5. Verify the board's I²C pins, OLED address and analog voltage limits. Configure or disable the CO₂ ADC input as needed.
6. Open `IndoorAirQualityMonitor.ino` in Arduino IDE, select the correct board and port, and upload. Use Serial Monitor at 115200 baud.

On Linux, create local configuration files with

```bash
cd firmware/IndoorAirQualityMonitor
cp config.example.h config.h
cp certificates.example.h certificates.h
```

## CO₂ calibration

The default firmware reports ADC input millivolts. The original sketch used a fixed conversion and voltage offset. Enable `ENABLE_CO2_PPM` only after determining `CO2_PPM_PER_MV` and `CO2_PPM_OFFSET` for the actual sensor and voltage divider. A linear model may not suit every sensor. Account for warm-up and compensation requirements.

## Hardware reference

[Original circuit diagram](docs/historical-circuit-reference.png) shows a BME280 and an infrared CO₂ module. The revised sketch uses BME680. Verify wiring against the actual components before connecting them.

## Firmware status

The revised code has not been compiled or tested on physical hardware. Check library versions, the sensor calibration and cloud configuration before deployment.

## Security and attribution

Never commit `config.h`, API tokens, Wi-Fi passwords or private keys. If credentials were previously committed, rotate them and review repository history. The original project was a 2024 team course project. Add team members and individual contributions and confirm permission to share the original media, especially where people appear in the demo.
