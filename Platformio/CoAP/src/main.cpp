/* 
Proyecto: MQTT
Placa: ESP32 

[CONCEPTOs] 
- Constrainer Applicaition Protocol (CoAP) es un protocolo servidor-cliente por medio del HTTP. 
CoAp esta diseñado para utilizarse en dispositivos limitados y de baja potencia en IoT.
Generalmente se usa con UDP, pero puede funcionar con cualquier protocolo de transporte. 
Respecto a la seguridad, podemos utilizar el DTLS como capa de seguridad para el CoAP.

[QUÉ HAREMOS] 
Con el sensor de temperatura y humedad, DHT11, publicaremos sus parametros en diferentes partes del MQTT.

[COMPONENTES] 
- Modulo DTH11 
*/


#include <Arduino.h> 
#include <string.h> 
#include <stdint.h>
#include <sys/socket.h>
#include <stdlib.h>

#include "freertos/FreeRTOS.h" 
#include "freertos/task.h" 
#include "freertos/event_groups"

#include "esp_log.h"
#include "esp_event.h"
#include "app_temp.h"
#include "app_wifi.h"

#include "coap.h"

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

const static char *TAG = "app";
static int temperature, humidity;

void app_main() {

  connect_wifi_params_t = {
    .on_connected = handle_wifi_connect,
    .on_failed = handle_wifi_failed
  };

  appwifi_connect(cbs);
}

static void sensor_server (void *p) {

  coap_context_t *ctx = NULL;
  coap_address_t serv_adddr;
  coap_resourse_t *temp_resource = NULL; 
  coap_resourses_t *hum_resource = NULL; 

  coap_set_log_level (LOG_DEBUG); 

  while (1)  {

    coap_address_init(&serv_adddr);
    serv_adddr.addr.sin.sin_family =AF_INET; 
    serv_addr.addr.sin.sin_port = htons(COAP_DEFAULT_PORT);
    ctx = coap_new_context(NULL);
    coap_new_endpoint(ctx, &serv_addr, COAP_PROTO_UDP);

    // Temperatura
    temp_resource = coap_resourse_init(coap_make_str_const("temperature"), 0)
    coap_register_handler(temp_resource, COAP_REQUEST_GET, handle_sensor_get);
    coap_add_resource(ctx, temp_resource);

    // Humedad
    hum_resource = coap_resource_init(coap_make_str_const("humidity"), 0);
    coap_register_handler(hum_resource, COAP_REQUEST_GET, handle_sensor_get);
    coap_add_resource(ctx, hum_resource);

    while (1) {

      int result = coap_run_once(ctx, 2000); 

      if (result < 0) {
        break;
      }
    }

    coap_free_context(ctx);
    coap_cleanup();
  }

  vTaskDelete(NULL);
}

static void handle_sensor_get(
  coap_context_t *ctx, coap_resource_t *resource, coap_session_t *session, coap_pdu_t *request,
  coap_binary_t *token, coap_string_t *query, coap_pdu_t *response) {
    
    char buff[100]< 
    memset(buff, 0, sizeof(buff));

    if (!strcmp("temperature", (const char *)(resource>uri_path->s))) {

      sprintf(buff, "{\"temperature\": %ad}", temperature);
    }

    else {
      sprintf(buff, "{\"humidity\": %ad}", humidity);
    }

  coap_add_data_blocked_response(resource, session, request, response, token, COAP_MEDIATYPE_APPLICATION_JSON, 0, strlen(buff), (constuint8_t*)buff);

}