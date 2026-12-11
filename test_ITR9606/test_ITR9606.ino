#include "TimerOne.h"

const byte pinSensor = 2;
volatile unsigned long pulsos = 0;
volatile double rpm = 0;

// Mantén exactamente la misma resolución con la que hiciste esta prueba:
int resolucion = 20; 

// --- CONSTANTES DE CALIBRACIÓN OBTENIDAS DE TU REGRESIÓN ---
const double FACTOR_M = 0.000626; // Pendiente (m/s por cada RPM)
const double OFFSET_B = 1.56;     // Velocidad base / arranque (m/s)

unsigned long tiempoAnterior = 0;
const long timeSerial = 1000; // Imprime cada 1 segundo

void setup() {
  Serial.begin(9600);
  pinMode(pinSensor, INPUT_PULLUP);
  
  Timer1.initialize(1000000); // Interrupción cada 1 segundo exacto
  Timer1.attachInterrupt(calcularRPM);
  attachInterrupt(digitalPinToInterrupt(pinSensor), deteccion, FALLING);
}

void loop() {
  if (millis() - tiempoAnterior >= timeSerial) {
    noInterrupts();
    double rpmActual = rpm;
    interrupts();

    double viento_ms = 0.0;
    
    // Si la hélice está girando, aplicamos tu ecuación calibrada
    if (rpmActual > 0) {
      viento_ms = (FACTOR_M * rpmActual) + OFFSET_B;
    }
    
    double viento_kmh = viento_ms * 3.6;

    Serial.print("RPM: ");
    Serial.print(rpmActual, 0);
    Serial.print(" | Viento: ");
    Serial.print(viento_ms, 2);
    Serial.print(" m/s (");
    Serial.print(viento_kmh, 1);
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