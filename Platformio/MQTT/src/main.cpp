/* 
Proyecto: MQTT
Placa: ESP32 

[CONCEPTOs] 
- Message Queue Telemetry Transport (MQTT) es un protocolo de comunicacion varios-a-varios.
El MQTT tiene 'topicos' que son como organizamos la informacion en el MQTT. 
Ahi 'Publicadores' que mandan mensajes, y 'Subscriptores' que reciben mensajes. Se puede lograr ambos simultaneamente.
El TCP es el protocolo de transporte y, TSL puede ser para la seguridad de comunicacion.

Quality of Service (QoS) en los canales del MQTT, de nivel 0 al 2, refleja que tan preciso queremos que sea la llegada de los mensajes.


[QUÉ HAREMOS] 
Con el sensor de temperatura y humedad, DHT11, publicaremos sus parametros en diferentes partes del MQTT.

[COMPONENTES] 
- Modulo DTH11

[CONFIGURACION] 

*/

#include <Arduino.h> 
#include <string.h> 
#include <stdlib.h>
#include <freertos/FreeRTOS.h> 
#include <freertos/task.h> 
#include <tsl2561.h> 

#include "esp_log.h"
#include "mqtt_client.h"
#include "app_temp.h"
#include "app_wifi.h"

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

#define DHT11_PIN 17

#ifndef app_temp_h_ // Lectura del DTH11
#define app_temp_h_
typedef void (*tem_ready_f) (int, int);

void apptemp_init(temp_ready_f cb);
#endif

#ifndef app_wifi_h_ // Conecta el WIFI al ESP32 
#define app_wifi_h_
typedef void (*on_connected_f) (void);
typedef void (*on_failed_f) (void);
typedef struct {
  on_connected_f on_connected;
  on_failed_f on_failed;
} connect_wifi_params_t,

void appwifi_connect(connect_wifi_params_t);
#endif 

#define TAG "app"
#ifndef MQTT_BROKER_URL
#define MQTT_BROKER_URL "mqtt://"
#endif

#define SENSOR_NO "1"
#define ENABLE_TOPIC "home/" SENSOR_NO "/enable"
#define TEMP_TOPIC "/homee" SENSOR_NO "/enable"

#define TEMP_TOPIC "home/temperature/a" SENSOR_NO
#define HUM_TOPIC "home/humidity/" SENSOR_NO

static esp_mqtt_client_handle_t = NULL;
static bool enabled = false;

void app_main() {
  
  esp_event_loop_create_default();
  connect_wifi_params_t = {
    .on_connected = handle_wifi_connect,
    .on_failed = handle_wifi_failed
  };

  appwifi_connect(cbs);
}

static void handle_wifi_connect (void) {

  esp_mqtt_client_config_t mqtt_cfg = {
    .uri = MQTT_BROKER_URL,
  };

  client = esp_mqtt_client_init(&mqtt_cfg);

  esp_mqtt_client_register_event (client, ESP_EVENT_ANY_ID, handle_mqtt_events, NULL);
  esp_mqtt_client_start(client);
  apptemp_init(publish_reading);
} 

static void handle_wifi_failed (void) {
  ESP_LOGE(TAG, "wifi failed");
}

static void handle_mqtt_events (void *handle_args, esp_event_base_t base, int32_t event_id, void *event_data) {
  esp_mqtt_event_handle_t = event_data;
  
  swtich((esp_mqtt_event_id_t)event_id) {
    
    case MQTT_EVENT_CONNECTED:
    
      ESP_LOGI(TAG, "mqtt broker connected");
      esp_mqtt_client_subscribe(client, ENABLE_TOPIC, 0);
    break;

    case MQTT_EVENT_DATA: 
    if (!strncmp(event>topic, ENABLE_TOPIC, event>topic_len)) {

      enabled = event>data[0] - '0';
    }  
  break;  
  
  case MQTT_EVENT_ERROR: 
    ESP_LOGE(TAG, "errtype: %d", event>error_handle>error_type);
  break; 


  }
}

static void pubish_reading(int temp, int hum) {
  
  char buffer[5];
  if (client != NULL && enable) {
    esp_mqtt_client_publish(client, TEMP_TOPIC, itoa (temp, buffer, 10), 0, 1, 0);
    
    esp_mqtt_client_publish(client, HUM_TOPIC, itoa (hum, buffer, 10), 0, 1, 0); 
  }
}