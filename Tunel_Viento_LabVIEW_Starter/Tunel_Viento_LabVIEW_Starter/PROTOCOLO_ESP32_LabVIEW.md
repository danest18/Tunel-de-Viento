# Protocolo de telemetría ESP32 -> LabVIEW (V1)

## Puerto
- USB Serial / UART
- 115200 baud
- 8N1
- Un paquete por línea, terminado en LF (`\n`)
- Frecuencia recomendada para parámetros escalares: 20–25 Hz

## Paquete escalar
Formato:

`DATA,t_ms,temp_C,vib_rms,vib_peak,vib_freq_Hz,pitch_deg,wind_mps,rpm,lift_N,servo_deg,wing_id\n`

Ejemplo:

`DATA,153420,24.82,0.031,0.118,58.7,7.42,5.63,912.4,0.286,8.00,2412\n`

Campos:
1. t_ms — tiempo de la ESP32
2. temp_C — temperatura
3. vib_rms — RMS del piezo
4. vib_peak — pico del piezo
5. vib_freq_Hz — frecuencia dominante calculada por ESP32
6. pitch_deg — inclinación medida por IMU
7. wind_mps — velocidad del viento ya calculada/calibrada por ESP32
8. rpm — RPM del encoder
9. lift_N — sustentación ya calibrada en N
10. servo_deg — consigna/posición del servo
11. wing_id — 12, 2412 o 4412 según convención que definas

## Paquete opcional de vibración para V2
Para mostrar la señal temporal en LabVIEW:

`VIB,t_ms,fs_Hz,s0,s1,s2,...,sN\n`

Ejemplo corto:
`VIB,153500,1000,0.012,0.018,0.025,0.010,-0.003,...\n`

No es necesario para la primera versión del VI si solo se mostrarán RMS/pico/frecuencia dominante.

## Comandos LabVIEW -> ESP32 (opcionales)
- `SET_SERVO,10.0\n`
- `SET_WING,2412\n`
- `START\n`
- `STOP\n`

Si deseas que LabVIEW sea solo visualizador, omite estos comandos y controla el servo totalmente desde la ESP32.
