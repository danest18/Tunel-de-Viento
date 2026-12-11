#include "TimerOne.h"

const byte pinSensor = 2; // Pin digital 2 (equivale a interrupción 0 en Arduino Uno/Nano)
volatile unsigned long pulsos = 0; // 'volatile' es obligatorio para variables en interrupciones
volatile double rpm = 0;

// CAMBIA ESTE VALOR según el número de ranuras del disco o el número de aspas de tu hélice:
int resolucion = 20; 

unsigned long tiempoAnterior = 0;
const long timeSerial = 1000; // Actualizar cada 1 segundo (1000 ms)

void setup() {
  Serial.begin(9600);
  pinMode(pinSensor, INPUT); // Asegúrate de conectar el pin DO del sensor al pin 2
  
  Timer1.initialize(1000000); // 1 segundo en microsegundos
  Timer1.attachInterrupt(calcularRPM);
  
  // digitalPinToInterrupt(2) es más seguro y portable que poner '0' directamente
  attachInterrupt(digitalPinToInterrupt(pinSensor), deteccion, RISING);
}

void loop() {
  if (millis() - tiempoAnterior >= timeSerial) {
    // Copiamos el valor de rpm desactivando interrupciones un microsegundo para evitar lecturas corruptas
    noInterrupts();
    double rpmActual = rpm;
    interrupts();

    Serial.print("RPM: ");
    Serial.println(rpmActual);
    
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