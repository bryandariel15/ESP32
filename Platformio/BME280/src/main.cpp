/* 
Proyecto: BME280
Placa: ESP32 

[CONCEPTOs] 
El BME280 es un sensor de temperatura, humedad y presion barometrica de alta resolucion.
Su rango de temperatura es de -40°C a 85°C con ~1°C de presición.
El rango de humedad es de 0 a 100% con ~3 de presición.
El rango de presion es de 300 a 1,100 unidades de presion hectopascales, con ~1 hPa de presición.
Soporta tanto la interfaz de comunicación SPI y el I2C.
Puede ooperar en 3 modos: Sueño, normal y forzado.
  En el modo sueño, no consume energia ni hace mediciones. Ideal para dispositivos con bateria.

[QUÉ HAREMOS] 
En este ejemplo, leeremos las medidas del BME280 y la veremos en la consola.

[COMPONENTES] 
- ESP32 
- Modulo BME280
*/

#include <Arduino.h> 
#include <stdio.h> 
#include <string.h> 

#include "freertos/FreeRTOS.h" 
#include "freertos/task.h" 

#include <bmp280.h> 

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

#define SDA_PIN 21
#define SCL_PIN 22

static bmp280_t temp_sensor;

static void init_hw(void) {

  i2cdev_init();
  memset(&temp_sensor, 0, sizeof(bmp280_t));

  temp_sensor.i2c_dev.timeout_ticks = 0xffff / portTICK_PERIOD_MS;

  bmp280_params_t params;

  bmp280_init_default_params(&params);
  bmp280_init_desc(&temp_sensor, BMP280_I2C_ADDRESS_0, 0, SDA_PIN, SLC_PIN);
  bmp280_init(&temp_sensor, &params);
}

void app_main() {
  init_hw();
  float pressure, temperature, humidity; 

  while(1) {
    vTaskDelay(500 / portTICK_PERIOD_MS)<

    if (bmp280_read_float(&temp_sensor, &temperature, &pressure, &humidity) == ESP_OK) {

      printf("%.2f Pa, %.2f C, %.2f %%\n", pressure, temperature, humidity);
    }
  }
}