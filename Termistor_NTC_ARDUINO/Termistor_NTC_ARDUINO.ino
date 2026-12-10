const int PIN_LM35 = A0;

void setup() {
  // Usar referencia interna de 1.1V (1100 mV) para mayor resolución y estabilidad
  analogReference(INTERNAL);
  
  // Iniciar comunicación serial a 9600 baudios para LabVIEW VISA
  Serial.begin(9600);
}

void loop() {
  // Promediar 20 muestras para eliminar ruido eléctrico en la gráfica de LabVIEW
  float sumaADC = 0;
  for (int i = 0; i < 20; i++) {
    sumaADC += analogRead(PIN_LM35);
    delay(5);
  }
  float lecturaADC = sumaADC / 20.0;

  // Convertir lectura (0-1023) a grados Celsius:
  // Referencia = 1100 mV | Escala LM35 = 10 mV/°C -> (1100 / 10) = 110.0
  float temperaturaC = (lecturaADC * 110.0) / 1024.0;

  // Enviar únicamente el valor numérico con salto de línea (\n)
  Serial.println(temperaturaC, 2);

  // Completar ~500 ms entre envíos (100 ms de muestreo + 400 ms de espera)
  delay(400);
}