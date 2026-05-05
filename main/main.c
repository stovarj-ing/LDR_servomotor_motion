#include <stdio.h>                         // Incluye la biblioteca estandar para usar printf en la salida serial.
#include "freertos/FreeRTOS.h"             // Incluye las definiciones base de FreeRTOS usadas por ESP-IDF.
#include "freertos/task.h"                 // Incluye las funciones de tareas de FreeRTOS, como vTaskDelay.
#include "driver/gpio.h"                   // Incluye el controlador GPIO para configurar y escribir pines digitales.
#include "driver/ledc.h"                   // Incluye el controlador LEDC para generar senales PWM.
#include "esp_adc/adc_oneshot.h"           // Incluye el controlador ADC en modo oneshot para lecturas puntuales.

// -------- ADC --------                     // Seccion de definiciones relacionadas con las entradas analogicas.
#define LDR_LEFT_CHANNEL   ADC_CHANNEL_0    // Define el canal ADC donde esta conectado el LDR izquierdo.
#define LDR_RIGHT_CHANNEL  ADC_CHANNEL_1    // Define el canal ADC donde esta conectado el LDR derecho.

// -------- LEDs --------                    // Seccion de definiciones relacionadas con los LEDs indicadores.
#define LED_LEFT   GPIO_NUM_4               // Define el pin GPIO conectado al LED izquierdo.
#define LED_RIGHT  GPIO_NUM_5               // Define el pin GPIO conectado al LED derecho.

// -------- Servo PWM --------               // Seccion de definiciones relacionadas con el PWM del servo.
#define SERVO_PIN  GPIO_NUM_10              // Define el pin GPIO usado para enviar la senal PWM al servo.
#define PWM_FREQ   50                       // Define la frecuencia del PWM en Hz, tipica para servos.
#define PWM_RES    LEDC_TIMER_16_BIT        // Define la resolucion del temporizador PWM en 16 bits.
#define PWM_CH     LEDC_CHANNEL_0           // Define el canal LEDC que generara la senal PWM.

// -------- Constantes --------              // Seccion de constantes usadas en los calculos electricos.
#define VCC 3.3                             // Define el voltaje de alimentacion usado como referencia.
#define ADC_MAX 4095.0                      // Define el valor maximo del ADC de 12 bits.
#define R_FIXED 10000.0                     // Define la resistencia fija del divisor de voltaje en ohmios.

// -------- Duty para servo --------         // Seccion de limites del ciclo de trabajo para mover el servo.
#define DUTY_MIN  1638                      // Define el duty aproximado para un pulso de 1 ms.
#define DUTY_MAX  8192                      // Define el duty aproximado para un pulso de 2 ms.

void app_main(void)                         // Define la funcion principal que ejecuta ESP-IDF al iniciar.
{                                           // Abre el bloque principal de ejecucion del programa.
    // -------- ADC --------                // Inicia la configuracion del convertidor analogico-digital.
    adc_oneshot_unit_handle_t adc;          // Declara el manejador que representara la unidad ADC.
    adc_oneshot_new_unit(                   // Crea una nueva unidad ADC en modo oneshot.
        &(adc_oneshot_unit_init_cfg_t){     // Crea una configuracion temporal para inicializar el ADC.
            .unit_id = ADC_UNIT_1           // Selecciona la unidad ADC 1 del microcontrolador.
        },                                  // Termina la configuracion temporal de la unidad ADC.
        &adc                                // Entrega la direccion del manejador para guardar la unidad creada.
    );                                      // Finaliza la llamada que inicializa la unidad ADC.

    adc_oneshot_chan_cfg_t cfg = {          // Declara la configuracion comun para los canales ADC.
        .atten = ADC_ATTEN_DB_11            // Usa atenuacion de 11 dB para permitir leer voltajes mas altos.
    };                                      // Finaliza la estructura de configuracion del canal ADC.
    adc_oneshot_config_channel(             // Configura el canal ADC conectado al LDR izquierdo.
        adc,                                // Indica la unidad ADC que se configurara.
        LDR_LEFT_CHANNEL,                   // Indica el canal correspondiente al LDR izquierdo.
        &cfg                                // Aplica la configuracion definida anteriormente.
    );                                      // Finaliza la configuracion del canal izquierdo.
    adc_oneshot_config_channel(             // Configura el canal ADC conectado al LDR derecho.
        adc,                                // Indica la unidad ADC que se configurara.
        LDR_RIGHT_CHANNEL,                  // Indica el canal correspondiente al LDR derecho.
        &cfg                                // Aplica la misma configuracion de atenuacion.
    );                                      // Finaliza la configuracion del canal derecho.

    // -------- LEDs --------               // Inicia la configuracion de los LEDs como salidas digitales.
    gpio_config(                            // Llama a la funcion que configura pines GPIO.
        &(gpio_config_t){                   // Crea una configuracion temporal para los pines GPIO.
            .mode = GPIO_MODE_OUTPUT,       // Define los pines seleccionados como salidas digitales.
            .pin_bit_mask =                 // Define la mascara de bits con los pines que se configuraran.
                (1ULL << LED_LEFT) |        // Agrega el pin del LED izquierdo a la mascara.
                (1ULL << LED_RIGHT)         // Agrega el pin del LED derecho a la mascara.
        }                                   // Termina la configuracion temporal de GPIO.
    );                                      // Finaliza la configuracion de los LEDs.

    // -------- PWM SERVO --------          // Inicia la configuracion del PWM usado por el servo.
    ledc_timer_config(                      // Configura el temporizador LEDC que marcara el PWM.
        &(ledc_timer_config_t){             // Crea una configuracion temporal para el temporizador LEDC.
            .speed_mode =                   // Selecciona el modo de velocidad del periferico LEDC.
                LEDC_LOW_SPEED_MODE,        // Usa el modo de baja velocidad del LEDC.
            .timer_num = LEDC_TIMER_0,      // Usa el temporizador 0 para generar la base del PWM.
            .duty_resolution = PWM_RES,     // Usa la resolucion definida para el ciclo de trabajo.
            .freq_hz = PWM_FREQ             // Usa la frecuencia definida para servos.
        }                                   // Termina la configuracion temporal del temporizador.
    );                                      // Finaliza la configuracion del temporizador LEDC.

    ledc_channel_config(                    // Configura el canal LEDC conectado al pin del servo.
        &(ledc_channel_config_t){           // Crea una configuracion temporal para el canal PWM.
            .gpio_num = SERVO_PIN,          // Asigna el pin fisico donde saldra la senal PWM.
            .speed_mode =                   // Selecciona el modo de velocidad del canal LEDC.
                LEDC_LOW_SPEED_MODE,        // Usa el mismo modo de baja velocidad del temporizador.
            .channel = PWM_CH,              // Selecciona el canal LEDC definido para el servo.
            .timer_sel = LEDC_TIMER_0,      // Asocia este canal con el temporizador LEDC 0.
            .duty = 0                       // Inicia el canal con ciclo de trabajo en cero.
        }                                   // Termina la configuracion temporal del canal PWM.
    );                                      // Finaliza la configuracion del canal LEDC.

    int ldr_left, ldr_right;                // Declara las variables que guardaran las lecturas ADC de ambos LDR.

    while (1)                               // Inicia un bucle infinito para leer sensores y actualizar salidas.
    {                                       // Abre el bloque de instrucciones repetitivas.
        // -------- Lectura ADC --------    // Seccion donde se leen los dos sensores LDR.
        adc_oneshot_read(                   // Realiza una lectura puntual del canal ADC izquierdo.
            adc,                            // Usa la unidad ADC configurada previamente.
            LDR_LEFT_CHANNEL,               // Selecciona el canal del LDR izquierdo.
            &ldr_left                       // Guarda el valor leido en la variable ldr_left.
        );                                  // Finaliza la lectura del LDR izquierdo.
        adc_oneshot_read(                   // Realiza una lectura puntual del canal ADC derecho.
            adc,                            // Usa la unidad ADC configurada previamente.
            LDR_RIGHT_CHANNEL,              // Selecciona el canal del LDR derecho.
            &ldr_right                      // Guarda el valor leido en la variable ldr_right.
        );                                  // Finaliza la lectura del LDR derecho.

        // -------- Voltaje --------        // Seccion donde se convierte la lectura ADC a voltaje.
        float vL =                          // Declara y calcula el voltaje medido en el LDR izquierdo.
            (ldr_left / ADC_MAX) * VCC;     // Convierte el valor ADC izquierdo a voltios.
        float vR =                          // Declara y calcula el voltaje medido en el LDR derecho.
            (ldr_right / ADC_MAX) * VCC;    // Convierte el valor ADC derecho a voltios.
        if (vL < 0.01)                      // Verifica si el voltaje izquierdo es demasiado pequeno.
            vL = 0.01;                      // Ajusta el voltaje minimo para evitar divisiones problematicas.
        if (vR < 0.01)                      // Verifica si el voltaje derecho es demasiado pequeno.
            vR = 0.01;                      // Ajusta el voltaje minimo para evitar divisiones problematicas.

        // -------- Resistencia --------    // Seccion donde se estima la resistencia de cada LDR.
        float rL =                          // Declara y calcula la resistencia estimada del LDR izquierdo.
            R_FIXED * ((VCC / vL) - 1);     // Usa la formula del divisor de voltaje para el LDR izquierdo.
        float rR =                          // Declara y calcula la resistencia estimada del LDR derecho.
            R_FIXED * ((VCC / vR) - 1);     // Usa la formula del divisor de voltaje para el LDR derecho.

        // -------- Direccion de luz -------// Seccion donde se enciende el LED del lado con mas lectura ADC.
        gpio_set_level(                     // Cambia el estado logico del LED izquierdo.
            LED_LEFT,                       // Selecciona el pin del LED izquierdo.
            ldr_left > ldr_right            // Enciende el LED si el LDR izquierdo lee mas que el derecho.
        );                                  // Finaliza la actualizacion del LED izquierdo.
        gpio_set_level(                     // Cambia el estado logico del LED derecho.
            LED_RIGHT,                      // Selecciona el pin del LED derecho.
            ldr_right > ldr_left            // Enciende el LED si el LDR derecho lee mas que el izquierdo.
        );                                  // Finaliza la actualizacion del LED derecho.

        // -------- Angulo del servo -------// Seccion donde se calcula hacia donde debe girar el servo.
        int diff =                          // Declara la diferencia entre las lecturas de los dos LDR.
            ldr_left - ldr_right;           // Resta la lectura derecha a la izquierda para conocer el desbalance.

        // -------- Mapeo a grados -------- // Seccion donde se convierte la diferencia a un angulo entre 0 y 180.
        int angle =                         // Declara el angulo objetivo inicial del servo.
            90 + (diff / 20);               // Parte de 90 grados y desplaza segun la diferencia de luz.
        if (angle < 0)                      // Verifica si el angulo calculado quedo por debajo del minimo.
            angle = 0;                      // Limita el angulo minimo a 0 grados.
        if (angle > 180)                    // Verifica si el angulo calculado supero el maximo.
            angle = 180;                    // Limita el angulo maximo a 180 grados.

        // -------- Convertir a PWM --------// Seccion donde se traduce el angulo a ciclo de trabajo PWM.
        int duty =                          // Declara y calcula el duty que corresponde al angulo objetivo.
            DUTY_MIN +                      // Empieza desde el duty minimo del servo.
            (angle *                        // Escala el angulo dentro del rango total de movimiento.
             (DUTY_MAX - DUTY_MIN) / 180);  // Convierte 0-180 grados al rango DUTY_MIN-DUTY_MAX.
        ledc_set_duty(                      // Carga el nuevo valor de duty en el canal LEDC.
            LEDC_LOW_SPEED_MODE,            // Indica el modo de velocidad usado por el canal.
            PWM_CH,                         // Indica el canal PWM conectado al servo.
            duty                            // Entrega el ciclo de trabajo calculado.
        );                                  // Finaliza la asignacion del duty.
        ledc_update_duty(                   // Aplica el duty cargado para que el PWM cambie fisicamente.
            LEDC_LOW_SPEED_MODE,            // Indica el modo de velocidad usado por el canal.
            PWM_CH                          // Indica el canal PWM que debe actualizarse.
        );                                  // Finaliza la actualizacion del PWM.

        // -------- Serial --------         // Seccion donde se envia informacion por el monitor serial.
        printf(                             // Imprime las resistencias estimadas y el angulo calculado.
            "R_L: %.0f ohm | R_R: %.0f ohm | Angulo: %d grados\n", // Define el formato del mensaje serial.
            rL,                             // Entrega la resistencia izquierda al formato %.0f.
            rR,                             // Entrega la resistencia derecha al formato %.0f.
            angle                           // Entrega el angulo calculado al formato %d.
        );                                  // Finaliza el envio del mensaje por serial.

        vTaskDelay(                         // Pausa la tarea antes de repetir el ciclo.
            pdMS_TO_TICKS(200)              // Convierte 200 milisegundos a ticks de FreeRTOS.
        );                                  // Finaliza la pausa de la tarea.
    }                                       // Cierra el bloque del bucle infinito.
}                                           // Cierra la funcion principal app_main.
