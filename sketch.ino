#include <Wire.h>

const uint8_t MPU_ADDR      = 0x68; // MPU6050 I2C address
const int     LED_PIN       = 2;
const float   ALERT_G       = 1.80; // Alert threshold in g-force
const unsigned long SAMPLE_MS = 10; // 100 Hz sampling

float buf[3] = {1.0, 1.0, 1.0};
int   idx = 0;
unsigned long lastSample = 0;

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  Wire.begin(21, 22); // SDA = GPIO21, SCL = GPIO22

  // Wake up MPU6050 by writing 0 to Power Management register 0x6B
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x6B);
  Wire.write(0);
  Wire.endTransmission(true);
}

void loop() {
  unsigned long now = millis();
  if (now - lastSample < SAMPLE_MS) return;
  lastSample = now;

  unsigned long tStart = micros();

  // Request 6 bytes starting from ACCEL_XOUT_H (0x3B)
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x3B);
  Wire.endTransmission(false);
  Wire.requestFrom(MPU_ADDR, (uint8_t)6, (uint8_t)true);

  int16_t rawX = (Wire.read() << 8) | Wire.read();
  int16_t rawY = (Wire.read() << 8) | Wire.read();
  int16_t rawZ = (Wire.read() << 8) | Wire.read();

  // Convert raw 16-bit values to g-force (default scale: 16384 LSB/g)
  float ax = rawX / 16384.0;
  float ay = rawY / 16384.0;
  float az = rawZ / 16384.0;
  float rawMag = sqrt(ax * ax + ay * ay + az * az);

  // 3-sample Moving Average DSP Filter
  buf[idx] = rawMag;
  idx = (idx + 1) % 3;
  float filtMag = (buf[0] + buf[1] + buf[2]) / 3.0;

  bool alert = (filtMag > ALERT_G);
  digitalWrite(LED_PIN, alert ? HIGH : LOW);

  unsigned long execUs = micros() - tStart;
  Serial.print("Raw_g:"); Serial.print(rawMag, 2);
  Serial.print(" Filt_g:"); Serial.print(filtMag, 2);
  Serial.print(" Time_us:"); Serial.print(execUs);
  Serial.print(" Alert:"); Serial.println(alert ? 1 : 0);
}
