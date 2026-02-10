# Automated Smart Fan

An Arduino IoT Cloud based smart fan that automatically reacts to room temperature and humidity using a DHT11 sensor, controls fan speed/direction through a motor driver, and shows live status on an SSD1306 OLED.

## Improvements added

- **More efficient main loop**
  - Replaced blocking `delay()`-driven flow with a **non-blocking scheduler** based on `millis()`.
  - Sensor reads, display refreshes, and cloud sync now run at independent intervals.
- **Stability and reliability**
  - Added **sensor-read validation** (`isnan`) with safety stop when data is invalid.
  - Added **temperature smoothing** (moving average) to reduce noisy fan speed changes.
  - Added **fan hysteresis** to reduce rapid PWM oscillation.
- **New features**
  - **Humidity boost mode:** increases fan speed automatically at high humidity.
  - **Status line on OLED:** displays fan percentage and direction (`FWD`/`REV`) or sensor error.
  - **Cloud variable sync:** periodically publishes latest temperature and humidity to IoT Cloud variables.

## Hardware used

- ESP32 / Arduino board compatible with Arduino IoT Cloud
- DHT11 temperature & humidity sensor
- Motor + motor driver
- SSD1306 OLED display (I2C address `0x3C`)

## Main behavior

- Fan speed increases by temperature bands.
- At high temperatures, fan direction reverses for an exhaust mode.
- If humidity is very high, fan speed gets an additional boost.
- If sensor reading fails, fan is stopped for safety.

## Project files

- `Code/Automated_Smart_Fan/Automated_Smart_Fan.ino` – main firmware
- `Code/Automated_Smart_Fan/wiring.png` – wiring reference
