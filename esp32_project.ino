#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// OLED configuration
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1

Adafruit_SSD1306 display(
  SCREEN_WIDTH,
  SCREEN_HEIGHT,
  &Wire,
  OLED_RESET
);

// Sensor pins
#define TDS_PIN 35
#define TURBIDITY_PIN 32

// Thresholds (initial values; calibrate after testing)
#define TDS_LIMIT 500.0
#define TURBIDITY_LIMIT 3.0

// Voltage divider correction:
// 10k from sensor OUT to GPIO32
// 20k from GPIO32 to GND
#define DIVIDER_RATIO 1.5

// Temperature compensation
// No temperature sensor connected.
// Assumed water temperature = 25 C.
#define WATER_TEMP 25.0

float tdsValue = 0;
float turbidityVoltage = 0;
int tdsRaw = 0;
int turbidityRaw = 0;

float readTDS() {
  long total = 0;

  for (int i = 0; i < 30; i++) {
    total += analogRead(TDS_PIN);
    delay(10);
  }

  tdsRaw = total / 30;

  float voltage = analogReadMilliVolts(TDS_PIN) / 1000.0;

  // Temperature compensation
  float compensation =
    1.0 + 0.02 * (WATER_TEMP - 25.0);

  float compensatedVoltage = voltage / compensation;

  // TDS conversion formula
  float ec =
    (133.42 * compensatedVoltage *
     compensatedVoltage * compensatedVoltage
     - 255.86 * compensatedVoltage *
     compensatedVoltage
     + 857.39 * compensatedVoltage);

  float ppm = ec * 0.5;

  if (ppm < 0) ppm = 0;

  return ppm;
}

float readTurbidity() {
  long totalMilliVolts = 0;
  long totalRaw = 0;

  for (int i = 0; i < 30; i++) {
    totalMilliVolts += analogReadMilliVolts(TURBIDITY_PIN);
    totalRaw += analogRead(TURBIDITY_PIN);
    delay(10);
  }

  turbidityRaw = totalRaw / 30;

  float adcVoltage =
    (totalMilliVolts / 30.0) / 1000.0;

  // Reconstruct sensor-side voltage
  float sensorVoltage = adcVoltage * DIVIDER_RATIO;

  return sensorVoltage;
}

void showOLED() {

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

  bool good =
    (tdsValue <= TDS_LIMIT &&
     turbidityVoltage >= TURBIDITY_LIMIT);

  display.setCursor(0, 49);

  if (good) {
    display.println("STATUS: ACCEPTABLE");
  } else {
    display.println("STATUS: CHECK WATER");
  }

  display.display();
}

void setup() {

  Serial.begin(115200);

  analogReadResolution(12);

  analogSetPinAttenuation(
    TDS_PIN, ADC_11db
  );

  analogSetPinAttenuation(
    TURBIDITY_PIN, ADC_11db
  );

  Wire.begin(21, 22);

  if (!display.begin(
    SSD1306_SWITCHCAPVCC,
    0x3C
  )) {
    Serial.println("OLED initialization failed!");
    while (true) {
      delay(1000);
    }
  }

  display.clearDisplay();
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

  showOLED();

  bool good =
    (tdsValue <= TDS_LIMIT &&
     turbidityVoltage >= TURBIDITY_LIMIT);

  Serial.println("----------------------------");

  Serial.print("TDS: ");
  Serial.print(tdsValue);
  Serial.println(" ppm");

  Serial.print("TDS ADC: ");
  Serial.println(tdsRaw);

  Serial.print("Turbidity Voltage: ");
  Serial.print(turbidityVoltage, 2);
  Serial.println(" V");

  Serial.print("Turbidity ADC: ");
  Serial.println(turbidityRaw);

  Serial.print("Water Status: ");
  Serial.println(good ? "ACCEPTABLE" : "CHECK WATER");

  Serial.println("Pumps: MANUAL OPERATION");
  Serial.println("----------------------------");

  delay(1000);
}
