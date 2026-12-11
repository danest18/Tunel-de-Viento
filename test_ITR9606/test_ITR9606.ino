// PRUEBA ENCODER ITR9606 EN ARDUINO UNO (Flanco RISING)
#define PIN_ENCODER 2  // Pin D2 soporta interrupción externa INT0

const int RANURAS_ENCODER = 20;
const unsigned long TIEMPO_MUESTREO_MS = 200;

volatile unsigned long pulsosEncoder = 0;
volatile unsigned long ultimoPulsoMicros = 0;
unsigned long tiempoAnteriorLoop = 0;

void contarPulsoEncoder() {
  unsigned long tiempoActual = micros();
  // Filtro de ruido de 50 us (permite leer hasta ~60,000 RPM con 20 ranuras)
  if (tiempoActual - ultimoPulsoMicros > 50) {
    pulsosEncoder++;
    ultimoPulsoMicros = tiempoActual;
  }
}

void setup() {
  Serial.begin(115200);
  
  // Si usas resistencia pull-up externa (4.7k - 10k a 5V), puedes dejar INPUT o INPUT_PULLUP
  pinMode(PIN_ENCODER, INPUT_PULLUP);
  
  // Detecta el paso de BAJO a ALTO (cuando la parte sólida tapa el sensor)
  attachInterrupt(digitalPinToInterrupt(PIN_ENCODER), contarPulsoEncoder, RISING);
  
  Serial.println("--- PRUEBA ENCODER ITR9606 (RISING) ---");
  tiempoAnteriorLoop = millis();
}

void loop() {
  unsigned long tiempoActual = millis();
  
  if (tiempoActual - tiempoAnteriorLoop >= TIEMPO_MUESTREO_MS) {
    float deltaTiempoSeg = (tiempoActual - tiempoAnteriorLoop) / 1000.0;
    tiempoAnteriorLoop = tiempoActual;

    // Copia segura y reinicio del contador de pulsos
    noInterrupts();
    unsigned long pulsosCapturados = pulsosEncoder;
    pulsosEncoder = 0;
    interrupts();

    float rpmAnemometro = ((float)pulsosCapturados / RANURAS_ENCODER) * (60.0 / deltaTiempoSeg);

    Serial.print("Pulsos: ");
    Serial.print(pulsosCapturados);
    Serial.print(" | RPM: ");
    Serial.println(rpmAnemometro, 1);
  }
}