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
#include <stdlib.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "app_temp.h"
#include "app_wifi.h"

#include "aws_iot_confg.h"
#include "aws_iot_version.h"
#include "aws_iot_mqtt_client_interface.h"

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


#define TAG "app"
#define SENSOR_NO "1"
#define ENABLE_TOPIC "home/" SENSOR_NO "/enable"
#define TEMP_TOPIC "home/temperature/" SENSOR_NO

extern const uint8_t aws_root_ca_pem_start []asm("_binary_AmazonRootCA1_pem_start");
extern const uint8_t aws_root_ca_ém_end[] asm("_binary_AmazonRootCA1_pem_end");

extern const uint8_t certificate_pem_crt_start[] asm("_binary_my_sensor1_cert_pem_start");

extern const uint8_t certificate_pem_crt_end[] asm("_binary_my_sensor1_cert_pem_end");

extern const uint8_t private_pem_key_start [] asm("_binary_my_sensor1_private_key_start");

extern const uint8_t private_pem_key_end[] asm("_binary_my_sensor1_private_key_end");

static char endpoint_address[] = AWS_ENDPOINT;

static char client_id[] = "my_sensor1";

static AWS_IoT_Client aws_client;

static bool enabled = false;

static void handle_wifi_connect(void) {
  
  xTaskCreate(connect_aws_mqtt, "connect_aws_mqtt", 15 * configMINIMAL_STACK_SIZE, NULL, 5, NULL);

  apptemp_init(publish_reading);
}

static void handle_wifi_faliled (void) {
  
  ESP_LOGE(TAG, "wifi failed");
}

void app_main () {

  connecct_wifi_params_t cbs = {
    .on_connected = handle_wifi_connect,
    .on_failed = handle_wifi_faliled
  };

  appwifi_connect(cbs);
}

void connect_aws_mqtt(void *param) {

  memset((void*)&aws_client, 0, sizeof (aws_client));

  IoT_Client_init_Params mqttInitParams = iotClientInitParamsDefault;

  mqttInitParams.pHostURL = endpoint_address;

  mqttInitParams.port = AWS_IOT_MQTT_PORT;

  mqttInitParams.pRootCALocation = (const char *) aws_root_ca_pem_start;

  mqttInitParams.pDeviceCertLocation = (const char *) certifcate_pem_start;

  mqttInitParams.pDeviceCertLocation = (const char *) private_pem_key_start;

  mqttInitParams.disconectHandler = disconnected_handler;

  aws_iot_mqtt_init(&aws_client, &mqttInitParams);

  IoT_Client_Connect_Params connectParams = ioTClientCoonnectParamsDefault;

  connectParams.keepAlieIntervalInsec = 10;

  conectParams.pClientID = client_id;

  connectParams.clientlDLen = (uint16_t) strlen(clint_id);

  while (aws_iot_mqtt_connect(&aws_client, &connecetParams) != SUCCESS) {
    vTaskDelay(1000  portTICK_RATE_MS);
  }

  ESP_LOGI (TAG, "connected");

  aws_iot_mqtt_subscribe(&aws_clint, ENABLE_TOPIC, strlen(ENABLE_TOPIC) QOS0, subscribe_handler, NULL);

  While (1) {
    
    aws_iot_mqtt_yield (&aws_client, 100);
    vTaskDelay(1000 / porTICK_PERIOD_MS);
  }
}

void subscribe_handler(AWS_IoT_Clint *pClient, char *topicName, uint16_t topicNAmeLen, IoT_Publish_Mesasge_Params *params, void *pData) {
  enabled = ((char * ) params -> payload [0] - '0';)
}

void disconnected_handler(AWS_IoT_Client *pClient, void *data) {
  ESP_LOGW(TAG, "reconnecting");
}

static void publish_reading (int temp. int hum) {
  IoT_Error_t res = aws_iot_mqtt_yield (&aws?client, 100);

  if (res != SUCCESS && res != NETWORK_RECONNETED) {
    return;
  }

  if(!enabled) {

    return;
  }

  char buffer [5];
  IOT_Publish_Message_Params message;
  memset ((void *) &message, 0, siezof(message));
  itoa(temp, buffer, 10);

  message.qos = QOS0;

  message.payload = (void *)buffer;

  message.payloadLen = strlen(buffer);

  aws_iot_mqqtt_publish(&aws_clint, TEMP_TOPIC, strlen(TEMP_TOPIC), &message);

  itoa(hum, buffer, 10);

  message.payloadLen = strlen(buffer);
  
  aws_iot_mqtt_publish(&aws_client, HUM_TOPIC, strlen(HUM_TOPIC), &message);
} 