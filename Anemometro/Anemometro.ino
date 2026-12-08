const int pinAnemometro = A0;
const int numMuestras = 20; // Promedio para suavizar la turbulencia del ventilador

void setup() {
  Serial.begin(9600);
}

void loop() {
  long sumaADC = 0;

  // Toma varias muestras para filtrar ruido y ráfagas irregulares
  for (int i = 0; i < numMuestras; i++) {
    sumaADC += analogRead(pinAnemometro);
    delay(10);
  }

  float promedioADC = sumaADC / (float)numMuestras;

  // Convierte la lectura digital (0-1023) a voltaje (0-5 V)
  float voltaje = promedioADC * (5.0 / 1023.0);

  // Elimina el ruido residual mínimo cuando el ventilador está apagado
  if (voltaje < 0.03) {
    voltaje = 0.0;
  }

  // Conversión estándar del ZTS-3000 (0-30 m/s -> 6 m/s por cada Voltio)
  float velocidad_ms = voltaje * 6.0;
  float velocidad_kmh = velocidad_ms * 3.6;

  // Presión dinámica del viento (P = 0.5 * densidad_aire * v²) en Pascales (N/m²)
  float presion_Pa = 0.5 * 1.225 * velocidad_ms * velocidad_ms;

  Serial.print("Voltaje: ");
  Serial.print(voltaje, 2);
  Serial.print(" V | Velocidad: ");
  Serial.print(velocidad_ms, 2);
  Serial.print(" m/s (");
  Serial.print(velocidad_kmh, 1);
  Serial.print(" km/h) | Fuerza/Presion aire: ");
  Serial.print(presion_Pa, 1);
  Serial.println(" Pa");

  delay(500);
}