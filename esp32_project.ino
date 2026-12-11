/*
 * ESP32 Water Quality Monitoring System
 * Sensors: Analog TDS Sensor (GPIO 35), Analog Turbidity Sensor (GPIO 32)
 * Display: 128x64 SSD1306 OLED via I2C (SDA: GPIO 21, SCL: GPIO 22)
 */

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// OLED configuration
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define OLED_ADDRESS 0x3C

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// Sensor pins (ESP32 ADC1)
#define TDS_PIN 35
#define TURBIDITY_PIN 32

// Sampling configuration
#define SAMPLE_COUNT 30
#define SAMPLE_DELAY_MS 10

// Thresholds (initial values; calibrate after testing)
#define TDS_LIMIT 500.0        // Max acceptable TDS in ppm
#define TURBIDITY_LIMIT 3.0    // Min acceptable sensor voltage in Volts (higher = clearer)

// Voltage divider correction for turbidity sensor:
// 10k Ohm from sensor OUT to GPIO32, 20k Ohm from GPIO32 to GND
// V_sensor = V_adc * (10k + 20k) / 20k = V_adc * 1.5
#define DIVIDER_RATIO 1.5

// Assumed water temperature in Celsius (no temperature sensor connected)
#define WATER_TEMP 25.0

float tdsValue = 0.0;
float turbidityVoltage = 0.0;
int tdsRaw = 0;
int turbidityRaw = 0;

float readTDS() {
  long totalMilliVolts = 0;
  long totalRaw = 0;

  for (int i = 0; i < SAMPLE_COUNT; i++) {
    totalMilliVolts += analogReadMilliVolts(TDS_PIN);
    totalRaw += analogRead(TDS_PIN);
    delay(SAMPLE_DELAY_MS);
  }

  tdsRaw = totalRaw / SAMPLE_COUNT;
  float voltage = (totalMilliVolts / (float)SAMPLE_COUNT) / 1000.0;

  // Temperature compensation
  float compensation = 1.0 + 0.02 * (WATER_TEMP - 25.0);
  float compensatedVoltage = voltage / compensation;

  // Convert compensated voltage to Electrical Conductivity (EC) and TDS (ppm)
  float ec = (133.42 * compensatedVoltage * compensatedVoltage * compensatedVoltage
            - 255.86 * compensatedVoltage * compensatedVoltage
            + 857.39 * compensatedVoltage);

  float ppm = ec * 0.5;
  return (ppm < 0.0) ? 0.0 : ppm;
}

float readTurbidity() {
  long totalMilliVolts = 0;
  long totalRaw = 0;

  for (int i = 0; i < SAMPLE_COUNT; i++) {
    totalMilliVolts += analogReadMilliVolts(TURBIDITY_PIN);
    totalRaw += analogRead(TURBIDITY_PIN);
    delay(SAMPLE_DELAY_MS);
  }

  turbidityRaw = totalRaw / SAMPLE_COUNT;
  float adcVoltage = (totalMilliVolts / (float)SAMPLE_COUNT) / 1000.0;

  // Reconstruct original sensor-side voltage before the divider
  return adcVoltage * DIVIDER_RATIO;
}

void showOLED(bool isGood) {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);

  display.setCursor(0, 0);
  display.println("WATER QUALITY SYSTEM");
  display.drawLine(0, 11, 127, 11, SSD1306_WHITE);

  display.setCursor(0, 16);
  display.print("TDS: ");
  display.print(tdsValue, 0);
  display.println(" ppm");

  display.setCursor(0, 29);
  display.print("Turbidity: ");
  display.print(turbidityVoltage, 2);
  display.println(" V");

  display.drawLine(0, 42, 127, 42, SSD1306_WHITE);

  display.setCursor(0, 49);
  display.println(isGood ? "STATUS: ACCEPTABLE" : "STATUS: CHECK WATER");

  display.display();
}

void setup() {
  Serial.begin(115200);

  analogReadResolution(12);
  analogSetPinAttenuation(TDS_PIN, ADC_11db);
  analogSetPinAttenuation(TURBIDITY_PIN, ADC_11db);

  Wire.begin(21, 22);

  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS)) {
    Serial.println("OLED initialization failed!");
    while (true) {
      delay(1000);
    }
  }

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 20);
  display.println("WATER QUALITY");
  display.println("MONITORING SYSTEM");
  display.println("Initializing...");
  display.display();

  delay(2000);
  Serial.println("Water Quality Monitoring Started");
}

void loop() {
  tdsValue = readTDS();
  turbidityVoltage = readTurbidity();

  bool isGood = (tdsValue <= TDS_LIMIT && turbidityVoltage >= TURBIDITY_LIMIT);

  showOLED(isGood);

  Serial.println("----------------------------");
  Serial.print("TDS: ");
  Serial.print(tdsValue, 2);
  Serial.println(" ppm");

  Serial.print("TDS ADC: ");
  Serial.println(tdsRaw);

  Serial.print("Turbidity Voltage: ");
  Serial.print(turbidityVoltage, 2);
  Serial.println(" V");

  Serial.print("Turbidity ADC: ");
  Serial.println(turbidityRaw);

  Serial.print("Water Status: ");
  Serial.println(isGood ? "ACCEPTABLE" : "CHECK WATER");

  Serial.println("Pumps: MANUAL OPERATION");
  Serial.println("----------------------------");

  delay(1000);
}
