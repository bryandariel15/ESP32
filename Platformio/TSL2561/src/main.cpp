/* 
Proyecto: Sensor de luz TSL2561 
Placa: ESP32 

[CONCEPTO] 
El sensor TSL2561 nos permite medir la nivel ambiental de luz a traves del I2C o IIC, con 16-bit de resolcion.
Puede tener 3 diferentes direcciones de I2C. Se determina por el estado del pin ADDR-SEL.

El I2C es otro bus de comunicacion serial que soporta multiples dispositivos. 
Para usarlo, es necesario el Clock (CLK) y el (SDA).

[QUÉ HAREMOS] 
En este ejemplo, vamos a hacer que un LED se encienda dependiendo del nivel de luz ambiental.
A mayor nivel de luz (lux), menor intensidad. 

[COMPONENTES] 
- Modulo TSL2561
- Un LED
- Resistencia de 330 ohms

[CONFIGURACION] 
- build_flags = CONFIG_I2CDEV_TIME = 100000
*/

#include <Arduino.h> 
#include <string.h> 
#include <freertos/FreeRTOS.h> 
#include <freertos/task.h> 
#include <tsl2561.h> 
#include <driver/ledc.h> 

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

#define LED_INT   2
#define LED_GPIO  18
#define SDA_GPIO  21 // Datos
#define SLC_GPIO  22 // CLK

#define ADDR TSL2561_I2C_ADDR_FLOAT

static tsl2561_t light_sensor;
static ledc_channel_config_tledc_channel;

static void init_hw() {
  
  pinMode(LED_INT, OUTPUT);
  gpio_set_level(LED_INT, HIGH);

  // Inicializar el TSL2561 requiere bastantes pasos
  i2cdev_init();

  memset(&ligt_sensor, 0, sizeof(tsl2561_t));

  light_sensor.i2c_dev.timeout_ticks = 0xfff / portTICK_PERIOD_MS;
  tsl2561_init_desc(&light_sensor, ADDR, 0, SDA_GPIO, SLC_GPIO);
  tsl2561_init(&light_sensor);
  ledc_timer_config_t ledc_timer = {
    .duty_resolution = LEDC_TIMER_10_BIT, 
    .freq_hz = 1000, 
    .speed_mode = LEDC_HIGH_SPEED_MODE;
    .timer_num = LEDC_TIMER_0, 
    .clk_cfg = LEDC_AUTO_CLK,
  };

  // Configuracion del LED como PWM 
  ledc_timer_config(&ledc_timer); 
  ledc_channel.channel = LEDC_CHANNEL_0; 
  ledc_channel.duty = 0; 
  ledc_channel.gpio_num = LEDC_GPIO; 
  ledc_channel.speed_mode = LEDC_HIGH_SPEED_MODE; 
  ledc_channel.hpoint = 0; 
  ledc_channel.timer_sel = LEDC_TIMER_0; 
  ledc_channel_config(&ledc_channel);
}

static void set_led(uint32_tlux) {
  
  // Con esta funcion coontrolamos la luminosidad del LED
  // Cambiamos la luminosidad del LED acorde al parametro del lux
  uint32_t duty = 1023;

  // Apaga el LED si el hay mucha luminosidad
  if (lux > 50) {
    duty = 0;
  }

  // A luminosidad media, medio encendido 
  else if (lux > 20) {
    duty /= 2;
  }

  ledc_set_duty(ledc_channel.speed_mode, 
                ledc_channel.chanell, 
                duty);

  ledc_update_duty(ledc_channel.speed_mode, 
                ledc_channel.channel, 
              duty); 
}

void app_main() {
  
  init_hw();
  uint32_t lux;
  
  while(1) { // Lectura del sensor de luz
    vTaskDelay(500 / portTICK_PERIOD_MS); 

    if (tsl2561_read_lux(&light_sensor, &lux) == ESP_OK) { 
      printf("Lux: %u\n", lux); 
      set_led(lux); 
    } 
  } 
} 