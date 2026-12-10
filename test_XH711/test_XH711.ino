// PRUEBA INDIVIDUAL: CELDA DE CARGA HX711 en Arduino UNO
#include "HX711.h"

#define PIN_HX711_DT  4
#define PIN_HX711_SCK 5

HX711 celdaCarga;

float factorCalibracionHX711 = 420.50;
const float ALPHA_EMA_PESO = 0.35;
float pesoGramosFiltrado = 0.0;

void setup() {
  Serial.begin(115200);
  Serial.println("--- PRUEBA CELDA DE CARGA HX711 (ARDUINO UNO) ---");

  celdaCarga.begin(PIN_HX711_DT, PIN_HX711_SCK);
  celdaCarga.set_scale(factorCalibracionHX711);

  Serial.println("Realizando TARA... No toque la celda.");
  delay(1000);
  celdaCarga.tare(15);
  Serial.println("Tara lista. Comandos Serial: 't' (Tara) | '+10' o '-10' (Ajustar factor)");
}

void loop() {
  // Comandos de calibración en vivo
  if (Serial.available() > 0) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd == "t" || cmd == "T") {
      celdaCarga.tare(10);
      pesoGramosFiltrado = 0.0;
      Serial.println(">> TARA ACTUALIZADA <<");
    } else if (cmd.startsWith("+") || cmd.startsWith("-")) {
      factorCalibracionHX711 += cmd.toFloat();
      celdaCarga.set_scale(factorCalibracionHX711);
      Serial.print(">> NUEVO FACTOR: ");
      Serial.println(factorCalibracionHX711);
    }
  }

  if (celdaCarga.is_ready()) {
    float pesoCrudo = celdaCarga.get_units(1);
    pesoGramosFiltrado = (ALPHA_EMA_PESO * pesoCrudo) + ((1.0 - ALPHA_EMA_PESO) * pesoGramosFiltrado);

    Serial.print("Crudo_g: ");
    Serial.print(pesoCrudo, 2);
    Serial.print(" | Filtrado_g: ");
    Serial.println(pesoGramosFiltrado, 2);
  }

  delay(200);
}