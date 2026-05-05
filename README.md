# Programa LDR Instru

Proyecto de instrumentacion con ESP-IDF para leer dos sensores LDR, comparar la incidencia de luz entre ambos lados y orientar un servomotor de acuerdo con esa diferencia. El sistema tambien enciende LEDs indicadores para mostrar visualmente de que lado se detecta mayor lectura.

## Descripcion

Este firmware esta desarrollado para ESP32-C6 usando ESP-IDF. El programa realiza lecturas analogicas de dos LDR conectados a la unidad ADC, calcula el voltaje y la resistencia estimada de cada sensor, compara ambas lecturas y mueve un servo entre 0 y 180 grados mediante una senal PWM.

El objetivo del proyecto es servir como base para practicas de instrumentacion, sensores resistivos, conversion analogico-digital y control basico de actuadores.

## Caracteristicas

- Lectura de dos LDR mediante ADC en modo `oneshot`.
- Estimacion de voltaje a partir del valor ADC.
- Calculo aproximado de resistencia usando divisor de voltaje.
- Comparacion entre sensor izquierdo y sensor derecho.
- Indicacion visual con dos LEDs.
- Control de servomotor mediante PWM a 50 Hz.
- Salida por monitor serial con resistencias estimadas y angulo calculado.

## Hardware Requerido

- Placa ESP32-C6 compatible con ESP-IDF.
- 2 sensores LDR.
- 2 resistencias fijas de 10 kOhm para los divisores de voltaje.
- 2 LEDs.
- 2 resistencias limitadoras para LEDs.
- 1 servomotor compatible con PWM de 50 Hz.
- Fuente de alimentacion adecuada para el servo.
- Protoboard y cables de conexion.

## Conexiones

| Elemento | Pin / Canal configurado | Descripcion |
| --- | --- | --- |
| LDR izquierdo | `ADC_CHANNEL_0` | Entrada analogica del sensor izquierdo |
| LDR derecho | `ADC_CHANNEL_1` | Entrada analogica del sensor derecho |
| LED izquierdo | `GPIO_NUM_4` | Indica mayor lectura en el lado izquierdo |
| LED derecho | `GPIO_NUM_5` | Indica mayor lectura en el lado derecho |
| Servo | `GPIO_NUM_10` | Salida PWM para posicionamiento |

> En ESP32-C6, los canales ADC deben conectarse de acuerdo con el pinout oficial de la placa utilizada. Si tu modulo expone los canales ADC con nombres distintos, ajusta las constantes en `main/main.c`.

## Funcionamiento

1. Se inicializa la unidad `ADC_UNIT_1`.
2. Se configuran los canales ADC de los dos LDR con atenuacion de 11 dB.
3. Se configuran los GPIO de los LEDs como salidas digitales.
4. Se configura el periferico LEDC para generar PWM a 50 Hz.
5. En el ciclo principal:
   - Se leen los dos sensores LDR.
   - Se convierte cada lectura ADC a voltaje.
   - Se estima la resistencia de cada LDR con la formula del divisor de voltaje.
   - Se identifica que lado tiene mayor lectura.
   - Se enciende el LED correspondiente.
   - Se calcula el angulo del servo a partir de la diferencia entre lecturas.
   - Se actualiza el PWM del servo.
   - Se imprime el estado por monitor serial cada 200 ms.

## Formula de Resistencia

El programa estima la resistencia del LDR con la siguiente relacion:

```text
R_LDR = R_FIXED * ((VCC / V_LDR) - 1)
```

Donde:

- `R_FIXED` es la resistencia fija del divisor de voltaje, configurada en `10000.0` ohmios.
- `VCC` es el voltaje de referencia, configurado en `3.3 V`.
- `V_LDR` es el voltaje calculado desde la lectura ADC.

## Configuracion Principal

Las constantes principales se encuentran en `main/main.c`:

```c
#define LDR_LEFT_CHANNEL   ADC_CHANNEL_0
#define LDR_RIGHT_CHANNEL  ADC_CHANNEL_1

#define LED_LEFT   GPIO_NUM_4
#define LED_RIGHT  GPIO_NUM_5

#define SERVO_PIN  GPIO_NUM_10
#define PWM_FREQ   50

#define VCC 3.3
#define ADC_MAX 4095.0
#define R_FIXED 10000.0

#define DUTY_MIN  1638
#define DUTY_MAX  8192
```

Si cambias el cableado, actualiza estos valores antes de compilar.

## Requisitos de Software

- ESP-IDF instalado y configurado.
- CMake y Ninja, incluidos normalmente con ESP-IDF.
- Driver USB/serial correspondiente a tu placa.

El proyecto esta configurado para el objetivo:

```text
esp32c6
```

## Compilacion y Carga

Desde la raiz del proyecto:

```bash
idf.py set-target esp32c6
idf.py build
idf.py flash
idf.py monitor
```

Tambien puedes compilar, cargar y abrir el monitor serial en un solo comando:

```bash
idf.py flash monitor
```

Para salir del monitor serial:

```text
Ctrl + ]
```

## Salida Esperada

En el monitor serial se mostraran mensajes similares a:

```text
R_L: 8500 ohm | R_R: 12300 ohm | Angulo: 74 grados
R_L: 9100 ohm | R_R: 9800 ohm | Angulo: 88 grados
```

Los valores cambian segun la iluminacion recibida por cada LDR.

## Calibracion

Dependiendo del montaje fisico, la iluminacion ambiental y el servo utilizado, puede ser necesario ajustar:

- `R_FIXED`, si usas una resistencia diferente a 10 kOhm.
- `DUTY_MIN` y `DUTY_MAX`, para adaptar el rango real del servo.
- El factor usado en `angle = 90 + (diff / 20)`, para hacer el movimiento mas sensible o mas suave.
- La frecuencia de lectura, actualmente definida por `vTaskDelay(pdMS_TO_TICKS(200))`.

## Estructura del Proyecto

```text
.
|-- CMakeLists.txt
|-- sdkconfig              # Configuracion local generada por ESP-IDF
|-- main
|   |-- CMakeLists.txt
|   `-- main.c
|-- .devcontainer
`-- .vscode
```

## Notas para GitHub

Antes de subir el proyecto al repositorio, se recomienda no versionar la carpeta `build/`, ya que contiene archivos generados durante la compilacion. En este proyecto, `.gitignore` tambien excluye `sdkconfig`; por eso el comando `idf.py set-target esp32c6` forma parte de los pasos de preparacion.

## Licencia

Este proyecto no incluye una licencia definida. Si deseas publicarlo como software abierto, agrega un archivo `LICENSE` con la licencia que prefieras.
