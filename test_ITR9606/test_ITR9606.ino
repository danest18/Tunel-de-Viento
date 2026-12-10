// PRUEBA INDIVIDUAL: ENCODER ITR9606 en Arduino UNO
#define PIN_ENCODER 2  // Pin D2 soporta interrupción externa INT0

const int RANURAS_ENCODER = 20;
const unsigned long TIEMPO_MUESTREO_MS = 200;

volatile unsigned long pulsosEncoder = 0;
volatile unsigned long ultimoPulsoMicros = 0;
unsigned long tiempoAnteriorLoop = 0;

void contarPulsoEncoder() {
  unsigned long tiempoActual = micros();
  if (tiempoActual - ultimoPulsoMicros > 200) { // Antirrebote 200 us
    pulsosEncoder++;
    ultimoPulsoMicros = tiempoActual;
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_ENCODER, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PIN_ENCODER), contarPulsoEncoder, FALLING);
  
  Serial.println("--- PRUEBA ENCODER ITR9606 (ARDUINO UNO) ---");
  tiempoAnteriorLoop = millis();
}

void loop() {
  unsigned long tiempoActual = millis();
  if (tiempoActual - tiempoAnteriorLoop >= TIEMPO_MUESTREO_MS) {
    float deltaTiempoSeg = (tiempoActual - tiempoAnteriorLoop) / 1000.0;
    tiempoAnteriorLoop = tiempoActual;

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