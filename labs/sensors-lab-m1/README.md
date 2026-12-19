# sensors-lab-m1 · Tilt

An MPU6050 gyro module on the ESP32-S3's I2C bus, streamed as `roll,pitch` degrees at ~50 Hz.

## Wiring

| MPU6050 | ESP32-S3 |
|---|---|
| VCC | 3V3 (3.3 V only — never 5 V) |
| GND | GND |
| SDA | GPIO 8 |
| SCL | GPIO 9 |

## What it does

1. Scans the I²C bus and reads `WHO_AM_I` (0x68 = MPU6050, 0x70 = MPU6500/clone).
2. Wakes the chip, sets ±2 g accel range.
3. Polls accel X/Y/Z at 50 Hz, prints `roll,pitch` (degrees, one decimal).
4. Board RGB LED: green when within 30°, red when tipped further.

## Run

```sh
uv run pio run -d labs/sensors-lab-m1 -e sensors-lab-m1 -t upload -t monitor
```

## Notes

- `atan2(ay, az)` for roll, `atan2(-ax, sqrt(ay² + az²))` for pitch — no gyro integration needed.
- If nothing answers: check VCC is really 3.3 V and SDA/SCL are not swapped.
