// PRUEBA INDIVIDUAL: PIEZOELECTRICO en Arduino UNO
#define PIN_PIEZO A1

void setup() {
  Serial.begin(115200);
  Serial.println("--- PRUEBA SENSOR PIEZOELECTRICO (ARDUINO UNO) ---");
}

void loop() {
  int valorMaximoADC = 0;
  unsigned long inicioVentana = millis();

  // Ventana de 15 ms para capturar el pico de la onda de vibración
  while (millis() - inicioVentana < 15) {
    int lectura = analogRead(PIN_PIEZO);
    if (lectura > valorMaximoADC) {
      valorMaximoADC = lectura;
    }
  }

  // Conversión 10 bits (0-1023) a mV (0-5000 mV)
  float vibracionPiezo_mV = (valorMaximoADC * 5000.0) / 1023.0;

  Serial.print("ADC_Max: ");
  Serial.print(valorMaximoADC);
  Serial.print(" | Vibracion_mV: ");
  Serial.println(vibracionPiezo_mV, 1);

  delay(185); // Completa ~200 ms de ciclo
}