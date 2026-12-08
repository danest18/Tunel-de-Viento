#include <OneWire.h>
#include <DallasTemperature.h>

// Pin GPIO de la ESP32 conectado al cable amarillo (DATA)
// Se recomienda GPIO 4, 13, 14, 26 o 27 (evitar pines solo de entrada como GPIO 34-39)
const int PIN_DATOS = 4;

// Configuración de instancias OneWire y DallasTemperature
OneWire oneWire(PIN_DATOS);
DallasTemperature sensores(&oneWire);

void setup() {
  // Iniciar comunicación serial a 9600 baudios (igual que en Arduino UNO para LabVIEW)
  Serial.begin(9600);
  
  // Breve pausa para estabilizar el puerto serie de la ESP32 al iniciar
  delay(500);
  
  // Iniciar el sensor DS18B20
  sensores.begin();
}

void loop() {
  // Solicitar lectura de temperatura al sensor
  sensores.requestTemperatures(); 
  
  // Obtener temperatura en grados Celsius del primer sensor en el bus (índice 0)
  float temperaturaC = sensores.getTempCByIndex(0);

  // Verificar que la lectura sea válida antes de enviar
  if (temperaturaC != DEVICE_DISCONNECTED_C) {
    // Imprimir solo el número con 2 decimales y salto de línea (\n) para LabVIEW
    Serial.println(temperaturaC, 2);
  } else {
    // Código de error numérico fácil de identificar en LabVIEW
    Serial.println("-999.00");
  }

  // Tiempo de muestreo (500 ms)
  delay(500);
}