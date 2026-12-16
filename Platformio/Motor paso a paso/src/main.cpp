/* 
Proyecto: Motor paso a paso 
Placa: ESP32 

[CONCEPTO] 
Hay diferentes tipos de motores, agrupados en un grupo de tecnologia y casos de uso.
Uno de estos tipos es el motor paso a paso, que controla el posicionamiento y velocidad según la necesidad.

[QUÉ HAREMOS] 
Para este ejemplo, haremos que un motor gire como manecilla del reloj y contra-manesilla del reloj
a traves de un chip driver, que recibe la señal del microcontrolador.

[COMPONENTES] 
- 28BYJ-48 motor paso a paso
- Modulo driver de motor A4988 
- Resistencia de 4.7k para pull-up
- Capacitor de 100uF (esto es opcional)
- Encoder rotativo

[CONFIGURACION] 
- build_flags = CONFIG_I2CDEV_TIME = 100000
*/

#include <Arduino.h>
#include <stdio.h>
#include <stdef.h>

#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "rotenc.h"
#include "driver/mcpwm.h"
#include "soc/mcpwm_periph.h"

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

#define ROTENC_CLK_PIN  19
#define ROTENC_DT_PIN   21
#define MOTOR_DIR_PIN   22
#define MOTOR_STEP_PIN  2

static void init_hw(void) {
  
  rotenc_init(ROTENC_CLK_PIN, ROTENC_DT_PIN);
  gpio_config_t io_conf;
  io_conf.mode = GPIO_MODE_OUTPUT;
  io_conf.intr_type = GPIO_INTR_DISABLE;
  io_conf.pull_down_en = 0;
  io_conf.pull_up_en = 0;
  io_conf.pin_bit_mask = 0;
  io_conf.pin_bit_mask |= (1ULL << MOTOR_DIR_PIN);
  
  gpio_config(&io_conf);
  mcpwm_gpio_init(MCPWM_UNIT_0, MCPWM0A, MOTOR_STEP_PIN);
  mcpwm_config_t pwm_config; 
  pwm_config.frequency = 250; 
  pwm_config.cmpr_a = 0; 
  pwm_config.cmpr_b = 0; 
  pwm_config.counter_mode = MCPWM_UP_COUNTER; 
  pwm_config.duty_mode = MCPWM_DUTY_MODE_0; 
  mcpwm_init(MCPWM_UNIT_0, MCPWM_TIMER_0, &pwm_config); 
}

static int rotenc_pos = 0;
static int motor_pos = 0;

static void print_rotenc_pos(void *arg) {
  
  while (1) {
    rotenc_pos = rotenc_getPos();
    printf("pos: %d\n", rotenc_pos);
    vTaskSuspend(NULL);
  }
}

void app_main() {
  
  init_hw();
  rotenc_setPosChangedCallback(print_rotenc_pos);
  mcpwm_set_duty_in_us(MCPWM_UNIT_0, MCPWM_TIMER_0, MCPWM_GEN_A, 4000);
  int steps;
  int step_delay = 100;
    
  while (1) {
    
    if (motor_pos == rotenc_pos) { 
      vTaskDelay(100);
      continue;
      
    }

    steps = rotenc_pos - motor_pos;
    motor_pos = rotenc_pos;
    
    gpio_set_level((gpio_num_t) MOTOR_DIR_PIN, steps > 0);
    vTaskDelay(10);
    mcpwm_set_duty(MCPWM_UNIT_0, MCPWM_TIMER_0, MCPWM_GEN_A, 50);
    mcpwm_set_duty_type(MCPWM_UNIT_0, MCPWM_TIMER_0, MCPWM_GEN_A, MCPWM_DUTY_MODE_0);
    vTaskDelay(step_delay * abs(steps) / portTICK_PERIOD_MS);
    mcpwm_set_signal_low(MCPWM_UNIT_0, MCPWM_TIMER_0, MCPWM_GEN_A);
  }
} 