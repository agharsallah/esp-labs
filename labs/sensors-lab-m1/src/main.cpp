// Lesson M1: tilt.
// An MPU6050 gyro module on the ESP32-S3's I2C bus, streamed as "roll,pitch" degrees.
//
//   MPU6050    ESP32-S3
//   VCC    ->  3V3      (3.3 V only - never 5 V)
//   GND    ->  GND
//   SDA    ->  GPIO 8
//   SCL    ->  GPIO 9
//
// New ideas in this lesson:
//   - I2C: two shared wires (SDA data, SCL clock) that carry many devices by address.
//   - A register handshake: read WHO_AM_I first, so you know the chip is really there.
//   - Turning acceleration into angles: atan2 on the accel trio, no gyro integration needed.
//
// The sketch prints "roll,pitch" (degrees, one decimal) at about 50 Hz, the same shape the
// PeekChip dashboard and Skyflight game read.
#include <Arduino.h>
#include <Wire.h>

#include "pins.h"

namespace {

#ifndef PIN_IMU_SDA
#define PIN_IMU_SDA 8
#endif
#ifndef PIN_IMU_SCL
#define PIN_IMU_SCL 9
#endif

constexpr uint8_t kMpuAddress = 0x68;      // AD0 low. Some clones answer 0x69.
constexpr uint8_t kRegWhoAmI = 0x75;
constexpr uint8_t kRegPwrMgmt1 = 0x6B;
constexpr uint8_t kRegAccelXoutH = 0x3B;
constexpr uint16_t kPrintEveryMs = 20;     // ~50 Hz, like the real controller

uint8_t imuAddress = kMpuAddress;
bool imuOk = false;
uint32_t lastPrint = 0;

int16_t read16(uint8_t reg) {
  Wire.beginTransmission(imuAddress);
  Wire.write(reg);
  Wire.endTransmission(false);
  Wire.requestFrom(imuAddress, static_cast<uint8_t>(2));
  if (Wire.available() < 2) return 0;
  const int16_t hi = Wire.read();
  const int16_t lo = Wire.read();
  return static_cast<int16_t>((hi << 8) | lo);
}

bool begin(uint8_t address) {
  Wire.beginTransmission(address);
  Wire.write(kRegWhoAmI);
  if (Wire.endTransmission(false) != 0) return false;
  Wire.requestFrom(address, static_cast<uint8_t>(1));
  if (Wire.available() < 1) return false;
  const uint8_t who = Wire.read();
  log_i("WHO_AM_I = 0x%02X (0x68 = MPU6050, 0x70 = MPU6500/clone)", who);
  if (who == 0x00 || who == 0xFF) return false;  // no answer / floating bus

  Wire.beginTransmission(address);
  Wire.write(kRegPwrMgmt1);
  Wire.write(0x00);  // wake from sleep
  if (Wire.endTransmission() != 0) return false;

  Wire.beginTransmission(address);
  Wire.write(0x1C);   // ACCEL_CONFIG
  Wire.write(0x00);   // +/- 2 g, the most sensitive range
  return Wire.endTransmission() == 0;
}

void poll() {
  const int16_t ax = read16(kRegAccelXoutH);
  const int16_t ay = read16(kRegAccelXoutH + 2);
  const int16_t az = read16(kRegAccelXoutH + 4);

  const float roll = atan2f(ay, az) * 180.0f / PI;
  const float pitch = atan2f(-ax, sqrtf(static_cast<float>(ay) * ay + static_cast<float>(az) * az)) * 180.0f / PI;

  // The board LED gives a quick "is it level" glance: green OK, red past 30 degrees.
  const bool tilted = fabsf(roll) > 30.0f || fabsf(pitch) > 30.0f;
  rgbLedWrite(PIN_RGB, tilted ? 48 : 0, tilted ? 0 : 36, 0);

  Serial.printf("%.1f,%.1f\n", roll, pitch);
}

}  // namespace

void setup() {
  Serial.begin(115200);
  delay(1500);
  Wire.begin(PIN_IMU_SDA, PIN_IMU_SCL, 400000);
  log_i("I2C on SDA=%d SCL=%d @ 400 kHz", PIN_IMU_SDA, PIN_IMU_SCL);

  for (const uint8_t address : {kMpuAddress, static_cast<uint8_t>(0x69)}) {
    if (begin(address)) {
      imuAddress = address;
      imuOk = true;
      break;
    }
  }
  if (!imuOk) {
    log_e("No MPU6050 found on the bus. Check VCC=3V3, GND, SDA=8, SCL=9.");
    while (true) delay(1000);
  }
  log_i("MPU6050 at 0x%02X ready; streaming roll,pitch at 50 Hz", imuAddress);
}

void loop() {
  if (!imuOk) return;
  if (millis() - lastPrint < kPrintEveryMs) return;
  lastPrint = millis();
  poll();
}
