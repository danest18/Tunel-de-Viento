/*
- PROYECTO FINAL: ACONDICIONAMIENTO DE SEÑALES - TÚNEL DE VIENTO
- Plataforma: ESP32
- Sensores: LM35, MPU6050, Piezoeléctrico, Encoder ITR9606 (20 ranuras), HX711
 */

#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include "HX711.h"

//***** 1. DEFINICIÓN DE PINES (Seguros para ESP32) ******//
#define PIN_LM35        35    // ADC1_CH7 (Solo entrada analógica - Salida Vout del LM35)
#define PIN_PIEZO       34    // ADC1_CH6 (Solo entrada analógica)
#define PIN_ENCODER     27    // Interrupción externa (Salida DO del ITR9606)
#define PIN_HX711_DT    16    // Datos celda de carga
#define PIN_HX711_SCK   17    // Reloj celda de carga
// Nota: MPU6050 usa I2C por defecto en ESP32 -> SDA: GPIO 21, SCL: GPIO 22

//****** 2. CONSTANTES DE CALIBRACIÓN Y ACONDICIONAMIENTO ******//
const int RANURAS_ENCODER = 20;               // Disco de 20 ranuras
const unsigned long TIEMPO_MUESTREO_MS = 200; // Frecuencia de envío Serial (5 Hz)

// Factor inicial de calibración HX711 (Ajustable en tiempo real por Serial)
float factorCalibracionHX711 = 420.50;   

// Coeficientes de filtros digitales
const float ALPHA_COMPLEMENTARIO = 0.96; // 96% Giroscopio, 4% Acelerómetro (MPU6050)
const float ALPHA_EMA_PESO = 0.35;       // Suavizado exponencial para celda de carga
const float ALPHA_EMA_TEMP = 0.25;       // Suavizado exponencial para estabilidad del LM35

//****** 3. OBJETOS Y VARIABLES GLOBALES ******//
Adafruit_MPU6050 mpu;
HX711 celdaCarga;

// Variables para Interrupción del Encoder (volátiles por uso en ISR)
volatile unsigned long pulsosEncoder = 0;
volatile unsigned long ultimoPulsoMicros = 0;

// Variables de estado de los sensores
float temperaturaC = 0.0;
bool primeraLecturaTemp = true;
float rpmAnemometro = 0.0;
float vibracionPiezo_mV = 0.0;
float pesoGramosFiltrado = 0.0;

// Variables para Filtro Complementario MPU6050
float pitchAngulo = 0.0; // Ángulo de ataque del ala (grados)
float rollAngulo = 0.0;  // Alabeo del ala (grados)
float accelZ_g = 0.0;    // Aceleración vertical en G
unsigned long tiempoAnteriorMPU = 0;

// Temporizador no bloqueante
unsigned long tiempoAnteriorLoop = 0;

//****** 4. RUTINA DE INTERRUPCIÓN (ISR) PARA EL ENCODER ITR9606 ******//
void IRAM_ATTR contarPulsoEncoder() {
  unsigned long tiempoActual = micros();
  // Filtro antirrebote (debounce) por software de 200 us para evitar ruido del LM393
  if (tiempoActual - ultimoPulsoMicros > 200) {
    pulsosEncoder++;
    ultimoPulsoMicros = tiempoActual;
  }
}

//****** 5. CONFIGURACIÓN INICIAL (SETUP) ******//
void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n--- INICIANDO SISTEMA DE ADQUISICION TUNEL DE VIENTO ---");

  // --- Configurar ADC para Piezoeléctrico y LM35 ---
  analogReadResolution(12);       // Resolución de 12 bits (0 - 4095)
  analogSetAttenuation(ADC_11db); // Rango completo hasta ~3.3V
  pinMode(PIN_PIEZO, INPUT);
  pinMode(PIN_LM35, INPUT);

  // --- Configurar Encoder ITR9606 ---
  pinMode(PIN_ENCODER, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PIN_ENCODER), contarPulsoEncoder, FALLING);

  // --- Configurar MPU6050 ---
  if (!mpu.begin()) {
    Serial.println("ERROR: No se detecto el MPU6050. Revisa conexiones SDA/SCL.");
    while (1) delay(10);
  }
  mpu.setAccelerometerRange(MPU6050_RANGE_4_G);
  mpu.setGyroRange(MPU6050_RANGE_250_DEG);
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ); // Filtro pasa-bajos interno por hardware

  // --- Configurar HX711 y Rutina de Tara ---
  celdaCarga.begin(PIN_HX711_DT, PIN_HX711_SCK);
  celdaCarga.set_scale(factorCalibracionHX711);
  Serial.println("Realizando TARA de la celda de carga... No toque el ala.");
  delay(1000);
  celdaCarga.tare(15); // Promedia 15 lecturas en reposo para fijar el cero
  Serial.println("Tara completada.");
  Serial.println("COMANDOS SERIAL: Envia 't' para hacer Tara | Envia '+10' o '-10' para ajustar factor HX711");
  Serial.println("---------------------------------------------------------\n");

  tiempoAnteriorMPU = micros();
  tiempoAnteriorLoop = millis();
}

//****** 6. FUNCIONES DE LECTURA Y ACONDICIONAMIENTO POR SENSOR ******//

// Acondicionamiento LM35: Sobremuestreo calibrado en mV + Filtro EMA
float leerTemperaturaLM35() {
  uint32_t sumaMilivoltios = 0;
  const int NUM_MUESTRAS = 16;

  // Toma 16 muestras rápidas sin delay para no bloquear el filtro del MPU6050
  for (int i = 0; i < NUM_MUESTRAS; i++) {
    sumaMilivoltios += analogReadMilliVolts(PIN_LM35);
  }

  float promedio_mV = (float)sumaMilivoltios / NUM_MUESTRAS;
  float tempCruda = promedio_mV / 10.0; // Escala LM35: 10 mV / °C

  // Inicializar filtro en la primera lectura para evitar rampa desde 0 °C
  if (primeraLecturaTemp) {
    temperaturaC = tempCruda;
    primeraLecturaTemp = false;
  } else {
    temperaturaC = (ALPHA_EMA_TEMP * tempCruda) + ((1.0 - ALPHA_EMA_TEMP) * temperaturaC);
  }

  return temperaturaC;
}

// Acondicionamiento Piezo: Muestreo rápido para capturar el pico de vibración en mV
float leerVibracionPiezo() {
  int valorMaximoADC = 0;
  unsigned long inicioVentana = millis();
  
  // Muestrea durante 15 ms para capturar ondas de vibración (hasta ~65 Hz o más)
  while (millis() - inicioVentana < 15) {
    int lectura = analogRead(PIN_PIEZO);
    if (lectura > valorMaximoADC) {
      valorMaximoADC = lectura;
    }
  }
  // Convertir cuentas ADC (0-4095) a milivoltios (0 - 3300 mV)
  return (valorMaximoADC * 3300.0) / 4095.0;
}

// Acondicionamiento MPU6050: Filtro Complementario para ángulos limpios
void actualizarMPU6050() {
  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);

  unsigned long tiempoActual = micros();
  float dt = (tiempoActual - tiempoAnteriorMPU) / 1000000.0;
  tiempoAnteriorMPU = tiempoActual;

  // Aceleración en G (1G = 9.81 m/s^2)
  accelZ_g = a.acceleration.z / 9.81;

  // Calcular ángulos mediante acelerómetro (en grados)
  float accelPitch = atan2(-a.acceleration.x, sqrt(a.acceleration.y * a.acceleration.y + a.acceleration.z * a.acceleration.z)) * 180.0 / PI;
  float accelRoll  = atan2(a.acceleration.y, a.acceleration.z) * 180.0 / PI;

  // Integrar velocidad angular del giroscopio (rad/s a deg/s)
  float gyroPitchRate = g.gyro.y * 180.0 / PI;
  float gyroRollRate  = g.gyro.x * 180.0 / PI;

  // Fusión mediante Filtro Complementario
  pitchAngulo = ALPHA_COMPLEMENTARIO * (pitchAngulo + gyroPitchRate * dt) + (1.0 - ALPHA_COMPLEMENTARIO) * accelPitch;
  rollAngulo  = ALPHA_COMPLEMENTARIO * (rollAngulo + gyroRollRate * dt) + (1.0 - ALPHA_COMPLEMENTARIO) * accelRoll;
}

// Rutina interactiva para calibrar el HX711 sin tener que recompilar
void verificarComandosSerial() {
  if (Serial.available() > 0) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd == "t" || cmd == "T") {
      celdaCarga.tare(10);
      pesoGramosFiltrado = 0.0;
      Serial.println(">> TARA ACTUALIZADA <<");
    } else if (cmd.startsWith("+") || cmd.startsWith("-")) {
      float ajuste = cmd.toFloat();
      factorCalibracionHX711 += ajuste;
      celdaCarga.set_scale(factorCalibracionHX711);
      Serial.print(">> NUEVO FACTOR HX711: ");
      Serial.println(factorCalibracionHX711);
    }
  }
}

//****** 7. BUCLE PRINCIPAL (LOOP) ******//
void loop() {
  // 1. Revisar si enviaste comandos de calibración por el Monitor Serie
  verificarComandosSerial();

  // 2. Actualizar continuamente el filtro del MPU6050 para mantener precisión de integración
  actualizarMPU6050();

  // 3. Ejecutar adquisición consolidada y envío Serial cada TIEMPO_MUESTREO_MS (200 ms)
  unsigned long tiempoActual = millis();
  if (tiempoActual - tiempoAnteriorLoop >= TIEMPO_MUESTREO_MS) {
    float deltaTiempoSeg = (tiempoActual - tiempoAnteriorLoop) / 1000.0;
    tiempoAnteriorLoop = tiempoActual;

    // --- A. Cálculo de RPM (Encoder ITR9606) ---
    noInterrupts(); // Pausar interrupciones brevemente para leer variable segura
    unsigned long pulsosCapturados = pulsosEncoder;
    pulsosEncoder = 0;
    interrupts();
    
    // RPM = (pulsos / ranuras_por_vuelta) * (60 segundos / tiempo_transcurrido)
    rpmAnemometro = ((float)pulsosCapturados / RANURAS_ENCODER) * (60.0 / deltaTiempoSeg);

    // --- B. Lectura de Temperatura (LM35 con calibración mV y Filtro EMA) ---
    temperaturaC = leerTemperaturaLM35();

    // --- C. Lectura de Vibración (Piezoeléctrico) ---
    vibracionPiezo_mV = leerVibracionPiezo();

    // --- D. Lectura de Sustentación/Fuerza (HX711 con Filtro EMA) ---
    if (celdaCarga.is_ready()) {
      float pesoCrudo = celdaCarga.get_units(1); // Lectura rápida de 1 muestra
      // Aplicar filtro pasa-bajos exponencial
      pesoGramosFiltrado = (ALPHA_EMA_PESO * pesoCrudo) + ((1.0 - ALPHA_EMA_PESO) * pesoGramosFiltrado);
    }

//****** 8. IMPRESIÓN POR MONITOR SERIAL ******//
    Serial.print("Temp_C: ");          Serial.print(temperaturaC, 2);
    Serial.print("; RPM: ");           Serial.print(rpmAnemometro, 1);
    Serial.print("; Sustentacion_g: ");Serial.print(pesoGramosFiltrado, 2);
    Serial.print("; Vibracion_mV: ");  Serial.print(vibracionPiezo_mV, 1);
    Serial.print("; Pitch_deg: ");     Serial.print(pitchAngulo, 2);
    Serial.print("; Roll_deg: ");      Serial.print(rollAngulo, 2);
    Serial.print("; AccelZ_G: ");      Serial.println(accelZ_g, 3);
  }
}