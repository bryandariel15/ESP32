/* 
Proyecto: Electromechanical Relay (EMR) 
Placa: ESP32 

[CONCEPTO] 
Electromechanical Relay (EMR) es un dispositivo que cambia su salida ENCENDIDO y APAGADO dependiendo de la señal de entrada.
Puede ser activado directamente por un ESP32. Se le puede colocar una carga de alto voltaje o corriente en la señal de salida.


[QUÉ HAREMOS] 
En este ejemplo, vamos a usar el EMR para encender y apagarlo mediante la señal de entrada, sin utilizar la señal de salida.
Cuando el EMR enciende, es facil detectarlo porque hace un sonido de click.  

Utilizaremos un PIR, un sensor de movimiento, que activara el EMR.

[COMPONENTES] 
- Modulo EMR
- Modulo de 5V
- Convertidor logico de 5V o 3.3V
- Un PIR (passive infrared) 

[CONFIGURACION] 
- build_flags = CONFIG_I2CDEV_TIME = 100000
*/

#include <Arduino.h> 
#include <stddef.h>

#include <string.h> 
#include <freertos/FreeRTOS.h> 
#include <freertos/task.h> 
#include "driver/gpio.h"

///////////////////////////////////// 
/// Pines, Variables y Funciones /// 
/////////////////////////////////// 
/*
- Pines que no deberia usar 
  UART: 1, 3 
  Flash externo: 6-11 
  No existen fisicamente: 20, 24, 28-31 

- Pines disponibles
  Entrada y Salida: 4, 5, 13-19, 23, 25-27, 32-33.
  Solo Salida (recomendable): 2, 15 
  Solo entrada: 34-39.
  Recomendable ADC: 32-39.

  ◇ Ojo
    □ Todos los pines tiene PWM. 
    □ Pin 0, 2, 12 y 15 presenta problemas en arranque del ESP32. No usar de inmediato. 
    □ Pin 2 incluye encendido de LED interno. 
    □ Del pin 34-39 no cuentan con resistencias Pull-Up ni Pull-Down.
*/ 

#define RELAY_PIN 4 
#define PIR_PIN   5 

#define ESP_INTR_FLAG_DEFAULT 0 
#define STATE_CHECK_PERIOD 10000 

static void init_hw(void) {

  gpio_config_t io_conf;
  io_conf.mode = GPIO_MODE_OUTPUT;
  io_conf.pin_bit_mask = GPIO_RELAY_PIN_SEL;
  io_conf.intr_type = GPIO_INTR_DISABLE;
  io_conf.pull_down_en = 0;
  io_conf.pull_up_en = 0;

  gpio_config (&io_conf);
  io_conf.mode = GPIO_MODE_INPUT;
  io_conf.pin_bit_mask = GPIO_PIR_PIN_SEL;
  io_conf.intr_type = GPIO_INTR_POSEDGE;
  io_conf.pull_up_en = 1;

  gpio_config(&io_conf);
  gpio_install_isr_service(ESP_INTR_FLAG_DEFAULT);
  gpio_isr_handler_add(PIR_PIN, pir_handler, NULL);
}

static TickType_t next = 0;
const TickType_t period = STATE_CHECK_PERIOD / portTICK_PERIOD_MS;

static void IRAM_ATTR pir_handler(void *arg) {

  TickType_t now = xTaskGetTickCountFromISR();

  if (now > next) {
    gpio_set_level(RELAY_PIN, 1);
  }

  next = now + period;
}

static void open_relay(void *arg) {
  
  while (1) {
    TickType_t now = xTaskGetTickCount();

    if (now > next) {

      gpio_set_level(RELAY_PIN, 0);

      vTaskDelay(period);
    }

    else {

      vTaskDelay (next - now);
    }
  }
}

void app_main () {

  init_hw(); 
  xTaskCreate(open_relay, "openrl", configMINIMAL_STACK_SIZE, NULL, 5, NULL);
} 