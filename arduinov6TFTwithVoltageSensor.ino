#include <MCUFRIEND_kbv.h>
#include <Adafruit_GFX.h>

MCUFRIEND_kbv tft;

// Pins
const int currentPin = A0; // ACS712 OUT
const int voltagePin = A5; // Voltage sensor OUT

// ACS712 nominal sensitivity (change if you have 20A module)
float currentSensitivity = 0.185; // V per A for ACS712-05A
float voltageMultiplier   = 5.016; // default for common 0-25V modules (replace after calibration)

// Runtime-calculated zero
float currentZeroVoltage = 2.50; // will be measured at startup

void setup() {
  Serial.begin(9600);
  // TFT init
  uint16_t ID = tft.readID();
  if (ID == 0x0) ID = 0x9486;
  tft.begin(ID);
  tft.setRotation(1);
  tft.fillScreen(0x0000);

  // Auto-zero ACS712: make sure NO current is flowing through the sensor when this runs
  Serial.println("Auto-calibrating current sensor (ACS712). Remove any load now!");
  delay(500);
  const int samplesZero = 800;
  long sum = 0;
  for (int i = 0; i < samplesZero; i++) {
    sum += analogRead(currentPin);
    delay(2);
  }
  float avgRaw = sum / (float)samplesZero;
  float adcToVolts = 5.0 / 1023.0;
  currentZeroVoltage = avgRaw * adcToVolts;
  Serial.print("Auto-zero (V): ");
  Serial.println(currentZeroVoltage, 4);

  tft.setTextSize(2);
  tft.setTextColor(0xFFFF);
  tft.setCursor(10, 10);
  tft.println("Sensors initialized");
  delay(700);
}

void loop() {
  // Average samples for stable reading
  const int N = 150;
  long sumC = 0;
  long sumV = 0;
  for (int i = 0; i < N; i++) {
    sumC += analogRead(currentPin);
    sumV += analogRead(voltagePin);
    delay(3);
  }

  float avgC = sumC / (float)N;
  float avgV = sumV / (float)N;
  float adcToVolts = 5.0 / 1023.0;

  float vC = avgC * adcToVolts;     // ACS712 OUT voltage
  float vOut = avgV * adcToVolts;   // Voltage sensor OUT voltage

  // Current (A) using measured zero
  float current = (vC - currentZeroVoltage) / currentSensitivity; // note: vC - zero, positive if measured > zero
  // Convert sensor out to actual voltage
  float voltage = vOut * voltageMultiplier;

  // Noise/sanity handling
  if (abs(current) < 0.05) current = 0.0;
  if (voltage < 0.5) voltage = 0.0; // treat tiny values as zero

  // Serial debug
  Serial.print("ACS_OUT(V): ");
  Serial.print(vC, 3);
  Serial.print("  Zero(V): ");
  Serial.print(currentZeroVoltage, 4);
  Serial.print("  I(A): ");
  Serial.print(current, 3);
  Serial.print("  | SensorOUT(V): ");
  Serial.print(vOut, 3);
  Serial.print("  Vin_est(V): ");
  Serial.println(voltage, 2);

  // TFT display
  tft.fillScreen(0x0000);

  tft.setTextSize(3);
  tft.setCursor(10, 30);
  tft.setTextColor(0x07E0); // green
  tft.print("Current (A): ");
  tft.print(current, 3);

  tft.setCursor(10, 100);
  tft.setTextColor(0x001F); // blue
  tft.print("Voltage (V): ");
  tft.print(voltage, 2);

  // If voltage sensor reads exactly zero repeatedly, show a warning
  if (avgV == 0) {
    tft.setTextSize(2);
    tft.setCursor(10, 160);
    tft.setTextColor(0xF800); // red
    tft.print("Voltage sensor = 0V!");
    tft.setCursor(10, 188);
    tft.print("Check VIN, VIN- & VCC wiring");
    Serial.println("WARNING: Voltage sensor reading = 0. Check wiring: VIN+, VIN- tied to GND, and module VCC if required.");
  }

  delay(500);
}
