# Primera versión propuesta — Interfaz de Túnel de Viento en LabVIEW

## Objetivo
LabVIEW funciona únicamente como HMI/visualizador. La ESP32 adquiere, filtra y calcula los parámetros; LabVIEW recibe telemetría, actualiza indicadores/gráficas y orienta el modelo 3D del ala.

## Panel frontal recomendado

### Cabecera
- Título: **Túnel de Viento Instrumentado — Caracterización de Perfiles Alares**
- Estado de conexión: LED `ESP32 conectada`
- `VISA resource name` (COM)
- Baud rate: 115200
- Botones: `CONECTAR`, `INICIAR REGISTRO`, `DETENER`

### Columna izquierda — Ensayo
- Enum `Modelo de ala`:
  - NACA 0012
  - NACA 2412
  - NACA 4412
- Numeric indicator `Ángulo IMU [deg]`
- Numeric control `Ángulo objetivo servo [deg]` (opcional si también quieres enviar comandos)
- String `Estado del ensayo`

### Centro — Modelo 3D
- `3D Picture Control`
- Al cambiar `Modelo de ala`, cargar el STL correspondiente desde `Modelos_ASCII`.
- Aplicar la inclinación recibida de la IMU como rotación del objeto 3D.
- Los STL incluidos en este paquete ya están en ASCII, centrados y con la misma convención de ejes:
  - X = cuerda
  - Y = espesor
  - Z = envergadura

### Columna derecha — Valores instantáneos
- Temperatura [°C]
- Vibración RMS [V] o [g], según calibración
- Frecuencia dominante de vibración [Hz]
- Velocidad del viento [m/s]
- RPM hélice [rpm]
- Sustentación [N]
- Ángulo [deg]
- (Opcional) CL si la ESP32 ya lo calcula

### Parte inferior — Tab Control
1. `Aerodinámica`
   - Waveform Chart: Sustentación vs tiempo
   - Waveform Chart: Velocidad del viento vs tiempo
   - Waveform Chart: Ángulo vs tiempo
2. `Vibraciones`
   - Waveform Graph: señal temporal del piezo
   - Waveform Graph: FFT o espectro ya calculado por ESP32
   - Indicadores RMS, pico y frecuencia dominante
3. `Ambiente`
   - Waveform Chart: Temperatura vs tiempo
4. `Datos`
   - tabla con las últimas muestras / log

## Arquitectura de Block Diagram sugerida

### Opción V1 simple: Event Structure + Timeout
Un `While Loop` principal con `Event Structure`:

- `Timeout = 40 ms`: leer telemetría serial con VISA, parsear paquete y actualizar indicadores/charts.
- Evento `Modelo de ala: Value Change`: construir path relativo del STL, `Load STL Geometry VI`, `Create Object VI`, `Set Drawable` y guardar referencia del objeto en shift register.
- En cada muestra válida: usar `Set Rotation` / `Rotate Object` sobre la referencia del objeto 3D con el pitch recibido de la IMU.
- Evento `Ángulo objetivo servo: Value Change`: opcionalmente mandar `SET_SERVO,<deg>\n` por VISA Write.
- Evento `DETENER`: cerrar VISA y salir.

Para una segunda versión, separar adquisición y UI en dos loops Producer/Consumer con Queue.

## Nodos principales de LabVIEW

### Comunicación
- `VISA Configure Serial Port`
- `VISA Read`
- `VISA Write` (solo si se enviarán comandos al servo)
- `VISA Close`
- Termination char: LF (`\n`)

### Parseo
Para el protocolo CSV escalar:
- `Spreadsheet String To Array` o `Scan From String`
- convertir a cluster `Telemetry`

### 3D
Palette: Programming > Graphics & Sound > 3D Picture Control
- `Load STL Geometry VI`
- `Create Object VI`
- SceneObject method `Set Drawable`
- Transformation: `Set Rotation` o `Rotate Object`
- `3D Picture Control`

## Lógica de selección de STL

Case Structure según enum:
- NACA 0012 -> `Modelos_ASCII/NACA_0012_ASCII.stl`
- NACA 2412 -> `Modelos_ASCII/NACA_2412_ASCII.stl`
- NACA 4412 -> `Modelos_ASCII/NACA_4412_ASCII.stl`

Usar paths relativos al VI mediante `Current VI's Path` + `Strip Path` + `Build Path`; no fijar `C:\...`.

## Rotación del ala
Los STL están normalizados para que la cuerda sea X y la envergadura Z. Para visualizar pitch, rotar alrededor del eje Z (verificar sentido visual y cambiar signo si hace falta):

`theta_rad = pitch_deg * pi / 180`

Usar esa variable en la transformación del SceneObject.

## Nota sobre la vibración
Si quieres una gráfica temporal real del piezo y/o FFT, no basta con enviar un único valor de vibración. La ESP32 debe enviar bloques de muestras o una versión decimada de la señal. Para V1 se puede mostrar `vib_rms`, `vib_peak` y `vib_freq`, y añadir después un paquete tipo `VIB` para la forma de onda.
