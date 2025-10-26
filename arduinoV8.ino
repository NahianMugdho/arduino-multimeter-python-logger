#include <Wire.h>
#include <Adafruit_INA219.h>

Adafruit_INA219 ina219;

void setup(void) {
  Serial.begin(115200);
  while (!Serial) {
    delay(1);
  }

  Serial.println("Hello!");
  Serial.println("Initializing INA219 sensor...");

  // Keep trying until INA219 is detected
  while (!ina219.begin()) {
    Serial.println("⚠️ Failed to find INA219 chip. Retrying in 2 seconds...");
    delay(2000);
  }

  Serial.println("✅ INA219 sensor initialized successfully!");
  Serial.println("Measuring voltage and current with INA219 ...");
}

void loop(void) {
  float shuntvoltage = ina219.getShuntVoltage_mV();
  float busvoltage = ina219.getBusVoltage_V();
  float current_mA = ina219.getCurrent_mA();
  float power_mW = ina219.getPower_mW();
  float loadvoltage = busvoltage + (shuntvoltage / 1000);

  // Output in a single comma-separated line for easier parsing
  Serial.print(busvoltage); Serial.print(",");
  Serial.print(shuntvoltage); Serial.print(",");
  Serial.print(loadvoltage); Serial.print(",");
  Serial.print(current_mA); Serial.print(",");
  Serial.println(power_mW);

  delay(2000);
}
