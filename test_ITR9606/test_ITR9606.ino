#include "TimerOne.h"

const byte pinSensor = 2;
volatile unsigned long pulsos = 0;
volatile double rpm = 0;

int resolucion = 20; // Número de ranuras del disco encoder

// --- PARÁMETRO FÍSICO DE TU HÉLICE ---
// Mide el diámetro total de la hélice en METROS (ej. 15 cm = 0.15)
const double DIAMETRO_HELICE = 0.025; 
const double PI_VAL = 3.14159265;

unsigned long tiempoAnterior = 0;
const long timeSerial = 1000;

void setup() {
  Serial.begin(9600);
  pinMode(pinSensor, INPUT);
  
  Timer1.initialize(1000000);
  Timer1.attachInterrupt(calcularRPM);
  attachInterrupt(digitalPinToInterrupt(pinSensor), deteccion, RISING);
}

void loop() {
  if (millis() - tiempoAnterior >= timeSerial) {
    noInterrupts();
    double rpmActual = rpm;
    interrupts();

    // 1. Velocidad tangencial en m/s: (RPM / 60) * Perímetro
    double velocidad_ms = (rpmActual / 60.0) * (PI_VAL * DIAMETRO_HELICE);
    
    // 2. Conversión a km/h
    double velocidad_kmh = velocidad_ms * 3.6;

    Serial.print("RPM: ");
    Serial.print(rpmActual);
    Serial.print(" | Vel: ");
    Serial.print(velocidad_ms);
    Serial.print(" m/s (");
    Serial.print(velocidad_kmh);
    Serial.println(" km/h)");
    
    tiempoAnterior = millis();
  }
}

void deteccion() {
  pulsos++;
}

void calcularRPM() {
  rpm = ((double)pulsos / resolucion) * 60.0;
  pulsos = 0;
}