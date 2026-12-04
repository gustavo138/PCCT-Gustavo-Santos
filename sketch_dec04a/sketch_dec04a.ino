
#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>

Adafruit_MPU6050 mpu;

void setup() {
  Serial.begin(115200);

  Wire.begin(21, 22);

  Serial.println("Testing MPU6050...");

  if (!mpu.begin()) {
    Serial.println("ERROR: MPU6050 not found!");
    while (1) {
      delay(10);
    }
  }

  Serial.println("MPU6050 detected successfully!");

  mpu.setAccelerometerRange(
    MPU6050_RANGE_8_G
  );

  mpu.setGyroRange(
    MPU6050_RANGE_500_DEG
  );

  mpu.setFilterBandwidth(
    MPU6050_BAND_21_HZ
  );
}

void loop() {
  sensors_event_t a, g, temp;

  mpu.getEvent(&a, &g, &temp);

  Serial.println("-------------------");

  Serial.print("Accel X: ");
  Serial.print(a.acceleration.x);
  Serial.println(" m/s2");

  Serial.print("Accel Y: ");
  Serial.print(a.acceleration.y);
  Serial.println(" m/s2");

  Serial.print("Accel Z: ");
  Serial.print(a.acceleration.z);
  Serial.println(" m/s2");

  Serial.print("Gyro X: ");
  Serial.print(g.gyro.x);
  Serial.println(" rad/s");

  Serial.print("Gyro Y: ");
  Serial.print(g.gyro.y);
  Serial.println(" rad/s");

  Serial.print("Gyro Z: ");
  Serial.print(g.gyro.z);
  Serial.println(" rad/s");

  delay(500);
}
