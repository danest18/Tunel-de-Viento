// PRUEBA INDIVIDUAL: MPU6050 en Arduino UNO
#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>

Adafruit_MPU6050 mpu;

const float ALPHA_COMPLEMENTARIO = 0.96;
const unsigned long TIEMPO_MUESTREO_MS = 200;

float pitchAngulo = 0.0;
float rollAngulo = 0.0;
float accelZ_g = 0.0;

unsigned long tiempoAnteriorMPU = 0;
unsigned long tiempoAnteriorPrint = 0;

void setup() {
  Serial.begin(115200);
  Serial.println("--- PRUEBA MPU6050 (ARDUINO UNO) ---");

  if (!mpu.begin()) {
    Serial.println("ERROR: No se detecto el MPU6050. Revisa A4 (SDA) y A5 (SCL).");
    while (1) delay(10);
  }

  mpu.setAccelerometerRange(MPU6050_RANGE_4_G);
  mpu.setGyroRange(MPU6050_RANGE_250_DEG);
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);

  tiempoAnteriorMPU = micros();
  tiempoAnteriorPrint = millis();
}

void loop() {
  // Integración continua para no perder precisión angular
  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);

  unsigned long tiempoActualMicros = micros();
  float dt = (tiempoActualMicros - tiempoAnteriorMPU) / 1000000.0;
  tiempoAnteriorMPU = tiempoActualMicros;

  accelZ_g = a.acceleration.z / 9.81;

  float accelPitch = atan2(-a.acceleration.x, sqrt(a.acceleration.y * a.acceleration.y + a.acceleration.z * a.acceleration.z)) * 180.0 / PI;
  float accelRoll  = atan2(a.acceleration.y, a.acceleration.z) * 180.0 / PI;

  float gyroPitchRate = g.gyro.y * 180.0 / PI;
  float gyroRollRate  = g.gyro.x * 180.0 / PI;

  pitchAngulo = ALPHA_COMPLEMENTARIO * (pitchAngulo + gyroPitchRate * dt) + (1.0 - ALPHA_COMPLEMENTARIO) * accelPitch;
  rollAngulo  = ALPHA_COMPLEMENTARIO * (rollAngulo + gyroRollRate * dt) + (1.0 - ALPHA_COMPLEMENTARIO) * accelRoll;

  // Impresión cada 200 ms
  if (millis() - tiempoAnteriorPrint >= TIEMPO_MUESTREO_MS) {
    tiempoAnteriorPrint = millis();
    Serial.print("Pitch_deg: ");  Serial.print(pitchAngulo, 2);
    Serial.print(" | Roll_deg: "); Serial.print(rollAngulo, 2);
    Serial.print(" | AccelZ_G: "); Serial.println(accelZ_g, 3);
  }
}