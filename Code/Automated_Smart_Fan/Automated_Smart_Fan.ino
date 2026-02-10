// Arduino Cloud
#include "thingProperties.h"

// Motor pins
#define PIN_IN1 5
#define PIN_IN2 4
#define PIN_ENA 19

// DHT Sensor
#include "DHT.h"
#define DHT11Pin 15
#define DHTType DHT11

// OLED
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// Display settings
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

// Fan operating profile
const float FAN_LEVEL_1_TEMP = 28.0F;
const float FAN_LEVEL_2_TEMP = 32.0F;
const float FAN_LEVEL_3_TEMP = 36.0F;
const float FAN_REVERSE_TEMP = 40.0F;
const float FAN_MAX_TEMP = 45.0F;
const float FAN_HYSTERESIS = 0.5F;
const float HUMIDITY_BOOST_THRESHOLD = 75.0F;
const int HUMIDITY_BOOST_PWM = 25;

// Task intervals (non-blocking loop)
const unsigned long SENSOR_INTERVAL_MS = 2000;
const unsigned long DISPLAY_INTERVAL_MS = 500;
const unsigned long CLOUD_SYNC_INTERVAL_MS = 3000;

// Running average window
const uint8_t TEMP_FILTER_SAMPLES = 4;

DHT HT(DHT11Pin, DHTType);
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

float humi = 0.0F;
float tempC = 0.0F;
float tempF = 0.0F;

float tempSamples[TEMP_FILTER_SAMPLES] = {0};
uint8_t tempSampleIndex = 0;
uint8_t tempSamplesFilled = 0;

unsigned long lastSensorReadMs = 0;
unsigned long lastDisplayUpdateMs = 0;
unsigned long lastCloudSyncMs = 0;

int currentPWM = 0;
bool isReverse = false;
bool sensorHealthy = false;

float toFahrenheit(float celsius) {
  return (celsius * 1.8F) + 32.0F;
}

float getSmoothedTemp(float latestTemp) {
  tempSamples[tempSampleIndex] = latestTemp;
  tempSampleIndex = (tempSampleIndex + 1) % TEMP_FILTER_SAMPLES;
  if (tempSamplesFilled < TEMP_FILTER_SAMPLES) {
    tempSamplesFilled++;
  }

  float sum = 0.0F;
  for (uint8_t i = 0; i < tempSamplesFilled; i++) {
    sum += tempSamples[i];
  }
  return sum / tempSamplesFilled;
}

void setFan(int pwm, bool reverseDirection) {
  currentPWM = constrain(pwm, 0, 255);
  isReverse = reverseDirection;

  if (currentPWM == 0) {
    digitalWrite(PIN_IN1, LOW);
    digitalWrite(PIN_IN2, LOW);
    analogWrite(PIN_ENA, 0);
    return;
  }

  digitalWrite(PIN_IN1, reverseDirection ? LOW : HIGH);
  digitalWrite(PIN_IN2, reverseDirection ? HIGH : LOW);
  analogWrite(PIN_ENA, currentPWM);
}

int calculateFanPWM(float ambientTemp, float humidity) {
  int basePWM = 0;

  if (ambientTemp >= FAN_MAX_TEMP) {
    basePWM = 255;
  } else if (ambientTemp >= FAN_REVERSE_TEMP) {
    basePWM = 192;
  } else if (ambientTemp >= FAN_LEVEL_3_TEMP) {
    basePWM = 255;
  } else if (ambientTemp >= FAN_LEVEL_2_TEMP) {
    basePWM = 170;
  } else if (ambientTemp >= FAN_LEVEL_1_TEMP) {
    basePWM = 85;
  }

  // Feature: humidity-aware boost for better comfort
  if (humidity >= HUMIDITY_BOOST_THRESHOLD && basePWM > 0) {
    basePWM += HUMIDITY_BOOST_PWM;
  }

  return constrain(basePWM, 0, 255);
}

void updateFanControl() {
  if (!sensorHealthy) {
    setFan(0, false); // safety stop on invalid sensor data
    return;
  }

  const bool reverseMode = tempC >= FAN_REVERSE_TEMP;
  const int targetPWM = calculateFanPWM(tempC, humi);

  // Feature: hysteresis to reduce fan speed oscillation/noise
  if (abs(targetPWM - currentPWM) <= 10 && tempC > (FAN_LEVEL_1_TEMP - FAN_HYSTERESIS)) {
    return;
  }

  setFan(targetPWM, reverseMode);
}

void drawStatusLine() {
  display.setTextSize(1);
  display.setTextColor(WHITE);
  display.setCursor(0, 55);

  if (!sensorHealthy) {
    display.print("Sensor Error");
    return;
  }

  display.print("Fan:");
  display.print((currentPWM * 100) / 255);
  display.print("% ");
  display.print(isReverse ? "REV" : "FWD");
}

void oledDisplayHeader() {
  display.setTextSize(1);
  display.setTextColor(WHITE);
  display.setCursor(0, 0);
  display.print("Humidity");
  display.setCursor(62, 0);
  display.print("Temperature");
}

void oledDisplay(int size, int x, int y, float value, String unit) {
  int charLen = 12;
  int xo = x + charLen * 3.2;
  int xunit = x + charLen * 3.6;
  int xval = x;

  display.setTextSize(size);
  display.setTextColor(WHITE);

  if (unit == "%") {
    display.setCursor(x, y);
    display.print(value, 0);
    display.print(unit);
  } else {
    if (value <= 99) {
      xval = x + charLen;
    }
    display.setCursor(xval, y);
    display.print(value, 0);
    display.drawCircle(xo, y + 2, 2, WHITE);
    display.setCursor(xunit, y);
    display.print(unit);
  }
}

void refreshDisplay() {
  display.clearDisplay();
  oledDisplayHeader();

  if (sensorHealthy) {
    oledDisplay(3, 5, 22, humi, "%");
    oledDisplay(2, 70, 18, tempC, "C");
    oledDisplay(2, 70, 37, tempF, "F");
  }

  drawStatusLine();
  display.display();
}

void readSensors() {
  float rawHumidity = HT.readHumidity();
  float rawTempC = HT.readTemperature();

  if (isnan(rawHumidity) || isnan(rawTempC)) {
    sensorHealthy = false;
    Serial.println("DHT read failed, fan stopped for safety.");
    return;
  }

  sensorHealthy = true;
  humi = rawHumidity;
  tempC = getSmoothedTemp(rawTempC);
  tempF = toFahrenheit(tempC);

  Serial.print("Humidity: ");
  Serial.print(humi, 0);
  Serial.print("% | Temperature: ");
  Serial.print(tempC, 1);
  Serial.print(" C / ");
  Serial.print(tempF, 1);
  Serial.println(" F");
}

void syncCloudVariables() {
  // Keep dashboard variables fresh when available.
  // These variables are expected from thingProperties.h in Arduino IoT projects.
  TempC = tempC;
  Humi = humi;
}

void setup() {
  Serial.begin(115200);

  pinMode(PIN_IN1, OUTPUT);
  pinMode(PIN_IN2, OUTPUT);
  pinMode(PIN_ENA, OUTPUT);
  setFan(0, false);

  HT.begin();

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("SSD1306 allocation failed"));
    for (;;) {
      // Halt if display allocation fails.
    }
  }

  display.clearDisplay();
  display.display();

  initProperties();
  ArduinoCloud.begin(ArduinoIoTPreferredConnection);
  setDebugMessageLevel(2);
  ArduinoCloud.printDebugInfo();
}

void loop() {
  const unsigned long now = millis();
  ArduinoCloud.update();

  if (now - lastSensorReadMs >= SENSOR_INTERVAL_MS) {
    lastSensorReadMs = now;
    readSensors();
    updateFanControl();
  }

  if (now - lastCloudSyncMs >= CLOUD_SYNC_INTERVAL_MS) {
    lastCloudSyncMs = now;
    if (sensorHealthy) {
      syncCloudVariables();
    }
  }

  if (now - lastDisplayUpdateMs >= DISPLAY_INTERVAL_MS) {
    lastDisplayUpdateMs = now;
    refreshDisplay();
  }
}

void onTempCChange() {
  // Cloud callback placeholder.
}

void onHumiChange() {
  // Cloud callback placeholder.
}
