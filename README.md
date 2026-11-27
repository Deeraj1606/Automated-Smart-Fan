 Automated Smart Fan — IoT Temperature-Adaptive Fan Controller

![Arduino](https://img.shields.io/badge/Arduino-00878F?logo=arduino&logoColor=white)
![ESP32](https://img.shields.io/badge/ESP32-E7352C?logo=espressif&logoColor=white)
![C++](https://img.shields.io/badge/C++-00599C?logo=cplusplus&logoColor=white)
![Arduino IoT Cloud](https://img.shields.io/badge/Arduino_IoT_Cloud-00878F?logo=arduino&logoColor=white)
![License: MIT](https://img.shields.io/badge/License-MIT-green)

An ESP32-based smart fan controller that **automatically adjusts fan speed** based on real-time temperature readings from a DHT11 sensor. Displays live humidity and temperature on a 128x64 OLED screen and syncs data to **Arduino IoT Cloud** for remote monitoring.

## System Flow

```mermaid
graph LR
    DHT11["🌡️ DHT11 Sensor"] -->|temp + humidity| ESP32["⚡ ESP32 MCU"]
    ESP32 -->|I2C| OLED["📺 SSD1306 OLED (128x64)"]
    ESP32 -->|PWM via L298N| FAN["🌀 DC Fan Motor"]
    ESP32 -->|WiFi| Cloud["☁️ Arduino IoT Cloud"]

    subgraph Speed Logic
        S1["< 28°C → OFF"]
        S2["28-32°C → 33% speed"]
        S3["32-36°C → 67% speed"]
        S4["36-40°C → 100% speed"]
        S5["> 40°C → REVERSE (cooling)"]
    end

    ESP32 --> Speed Logic
```

## Hardware Components

| Component | Specification | Purpose |
|-----------|--------------|---------|
| ESP32 DevKit | Dual-core, WiFi + BLE | Main microcontroller |
| DHT11 | Temperature & humidity sensor | Environment sensing |
| SSD1306 OLED | 128x64 pixels, I2C | Live data display |
| L298N | Dual H-Bridge motor driver | Fan speed & direction control |
| DC Fan Motor | 5-12V brushed motor | Cooling output |
| Power Supply | 5V USB + 12V for motor | Dual-rail power |

## Wiring / Pin Map

| ESP32 Pin | Connected To | Function |
|-----------|-------------|----------|
| GPIO 15 | DHT11 DATA | Temperature & humidity input |
| GPIO 5 | L298N IN1 | Motor direction A |
| GPIO 4 | L298N IN2 | Motor direction B |
| GPIO 19 | L298N ENA | PWM speed control |
| GPIO 21 (SDA) | OLED SDA | I2C data |
| GPIO 22 (SCL) | OLED SCL | I2C clock |

## Speed Control Logic

The fan responds to five temperature zones with proportional PWM control:

| Temperature Range | PWM Value | Fan Behavior |
|-------------------|-----------|-------------|
| Below 28°C | 0 | Fan OFF |
| 28°C - 32°C | 85 (33%) | Low speed |
| 32°C - 36°C | 170 (67%) | Medium speed |
| 36°C - 40°C | 255 (100%) | Full speed |
| Above 40°C | 192-255 (reverse) | Reverse direction for extraction |

## Features

- **Automatic 5-tier speed control** based on ambient temperature
- **OLED real-time display** showing humidity (%), temperature (°C and °F)
- **Motor direction reversal** at extreme temperatures for air extraction
- **Arduino IoT Cloud integration** for remote monitoring and dashboard
- **Serial debug output** for development and calibration

## Project Structure

```
Automated-Smart-Fan/
├── Code/
│   └── Automated_Smart_Fan/
│       ├── Automated_Smart_Fan.ino    # Main firmware
│       └── thingProperties.h          # Arduino IoT Cloud config (auto-generated)
├── LICENSE
├── CONTRIBUTING.md
├── CODE_OF_CONDUCT.md
└── SECURITY.md
```

## Getting Started

### Prerequisites

- [Arduino IDE 2.x](https://www.arduino.cc/en/software) or Arduino CLI
- ESP32 board package installed (`esp32` by Espressif)
- Required libraries:
  - `DHT sensor library` by Adafruit
  - `Adafruit SSD1306`
  - `Adafruit GFX Library`
  - `ArduinoIoTCloud`
  - `Arduino_ConnectionHandler`

### Upload

1. Open `Code/Automated_Smart_Fan/Automated_Smart_Fan.ino` in Arduino IDE
2. Select board: **ESP32 Dev Module**
3. Configure your Arduino IoT Cloud Thing properties in `thingProperties.h`
4. Connect ESP32 via USB and upload

### Arduino IoT Cloud Setup

1. Create a Thing on [Arduino IoT Cloud](https://create.arduino.cc/iot/)
2. Add cloud variables: `humi` (float, READ), `tempC` (float, READ)
3. Link your ESP32 device and configure WiFi credentials
4. The dashboard will show live temperature and humidity charts

## License

MIT — see [LICENSE](LICENSE) for details.
