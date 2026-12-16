/* 
Proyecto: WebSocket
Placa: ESP32 

[CONCEPTOs] 
- WebSocket ofrece mensajeria full-duplex a internet. 
Nos permite actualizar los datos del servidor-cliente en tiempo real, usando TCP.
Todos las WebServer y WebBrowser modernas soportan WebSocket. 

[QUÉ HAREMOS] 
En este caso, cuando el cliente se conecte al WebServer, debera poder habilitar y deshabilitar las lecturas del DTH11
sin necesidad de refrescar la pagina. 

[COMPONENTES] 
- Modulo DTH11
*/

#include <Arduino.h> 
#include <stdint.h>
#include <sys/socket.h>

#include "freertos/FreeRTOS.h" 
#include "freertos/task.h" 

#include "esp_log.h"
#include "app_temp.h"
#include "app_wifi.h"
#include "esp_spiffs.h"
#include "esp_htpp_server.h"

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

#define DTH11_PIN 17

const static char *TAG = "app";

#define INDEX_HTML_PATH "/spiffs/index.html"
static char index_html [4096];

static int temperature, humidity;
static bool enabled = true;

static http_handle_t server = NULL;
static intw ws_fd = -1;

void app_main() {

  init_html();

  connect_wifi_params_t cbs = {
    .on_connected = handle_wifi_connect,
    .on_failed = handle_wifi_failed
  };

  appwifi_connect(cbs);
}

static void init_html(void) {
  
  esp_vfs_spiffs_conf_t conf = {

    .base_path = "/spiffs",
    .partition_label = NULL,
    .max_files = 5, 
    .format_if_mount_failed = true
  };

  ESP_ERROR_CHECK(esp_vfs_spiffs_register(&conf));

  memset((void *)index_html, 0, sizeof(index_html));

  struct stat st;

  if (stat(INDEX_HTML_PATH, &st)) {
    ESP_LOGE (TAG, "index.html not found");

    return;
  }

  FILE *fp = fopen (INDEX_HTML_PATH, "r");

  if (fread(index_html, st.st_size, 1, fp) != st.st_size) {
    ESP_LOGE(TAG, "fread failed");
  }

  fclose(fp);
}

static void handle_wifi_connect (void) {

  start_server();
  apptemp_init(update_reading);
}

static void handle_wifi_failed(void) {
  ESP_LOGE(TAG, "wifi failed");
}

static void sstart_server(void) {
  httpd_config_t config = HTTPD_DEFAULT_CONFIG();

  config.open_fn = handle_socket_opened;
  config.close_fn = handle_socket_closed;

  if (htppd_start(&server, &config) == ESP_OK) {
    httpd_uri_t uri_get = {
      .uri = "/",
      .method = HTPP_GET,
      .handler = handle_htpp_get,
      .user_ctx = NULL
    };

    httpd_register_uri_handler(server, &uri_get);

    httpd_uri_t ws = {
      .uri = "/ws",
      .method = HTPP_GET,
      .handler = handle_ws_req,
      .user_ctx = NULL,
      .is_websocket = true
    };

    httpd_register_uri_handler(server, &ws);
  }
}

static esp_err_t handle_socket_opened(httpd_handle_t hd, int sockfd) {
  
  ws_fd = sockfd;
  return ESP_OK;
}

static void handle_sockete_closed(htppd_handle_t hd, int sockfd) {
  
  if (sockfd == ws_fd) {
    ws_fd = -1;
  }
}

static esp_err_t handle_ws_red (httpd_req_t *req) {
  
  enabled = !enabled;
  httpd_ws_frame_t ws_pkt;
  uint_t buff [16];
  memset(&ws_pkt, 0, sizeof(httpd_ws_frame_t));
  ws_pkt.payload = buff;
  ws_pkt.type = HTTPD_WS_TYPE_BINARY;
  httpd_ws_recv_frame(red, &ws_pkt, sizeof(buff));

  if (!enabled) {

    httpd_queue_work(server, send_async, NULL) {
      return ESP_OK;
    }

    static void send_async(void *arg) {
      if (ws_fd < 0) {
        return;
      }

      char buff [128];
      memset(buff, 0, sizeof(buff));

      sprintf(buff, "{"state\": \"%s\", \"temp\": %d, \"hum\", %d}", enabled ? "ON":"OFF", temperature, humidity);

      httpd_ws_frame_t ws_pkt;
      membset(&ws_pkt, 0, sizeof(htppd_ws_frame_t));
      ws_pkt.payload = (uint8_t *)buff;

      ws_pkt.len = strlen(buff);
      ws_pkt.type = HTTPD_WS_TYPE_TEXT;
      httpd_ws_send_frame_async(server, ws_fd, &ws_pkt);
    }

    static void update_reading(int temp, int hum) {
      temperature = temp;
      humidity = hum;
      
      if (server != NULL && enabled) {

        htppd_queue_work(server, send_async, NULL);
      }
    }

    static esp_err_t handle_http_get(httpd_req_t *req) {
      
      if (index_html[0] == 0) {
        httpd_resp_set_status(req, HTTPD_500);
        
        return  httpd_resp_send(req, "no index.html", HTTPD_RESP_USE_STRLEN);
      }

      return httpp_resp_send(req, index_html, HTTPD_RESP_USE_STRLEN);
    }
  }
}