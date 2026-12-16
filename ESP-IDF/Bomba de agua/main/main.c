/* 
//////////////////////////////////////////////////////
// Esto lo ejecutamos usando ESP-IDF (Espressif) //// 
////////////////////////////////////////////////////  

Autor: Bryan Dariel Rondon Saldaña
Proyecto: Sistema automático de bombeo de agua 
Placa: ESP32-S2

[QUÉ HAREMOS] 
En este programa diseñaremos un sensor de nivel de agua que constará de lo siguiente: 
 Nivel 1: Nivel bajo. Enciende dos bombas para que inicie a llenar el tinaco. Un LED encendido.
 Nivel 2: Nive medio. Ambas bombas activas. Dos LEDs encendidos.
 Nivel 3: Nivel alto. Ambas bombas se detienen. Tres LEDs encendidos.
  Alerta: Detección de nivel de calentamiento de una o ambas bombas. Si una bomba no enciende, debe estar la otra.
    Ambas bombas cuentan con su buzzer respectivo.
  Anomalia: No puede estar encendido un nivel alto sin los anteriores. Buzzer aparte encendido.
 Nota: Debe haber un mensaje por estado.

Implementaremos una Máquina de Estados Finitos (FSM) y comunicación WebSocket. 

[TABLA DE VERDAD] 
Nu | N3 N2 N1 | B1 B2 | Estado 
0  | 0  0  0  | 1  1  | Inicio 
1  | 0  0  1  | 1  1  | Vacio 
2  | 0  1  0  | 0  0  | Anomalia 
3  | 0  1  1  | 1  1  | Llenando 
4  | 1  0  0  | 0  0  | Anomalia 
5  | 1  0  1  | 0  0  | Anomalia 
6  | 1  1  0  | 0  0  | Anomalia 
7  | 1  1  1  | 0  0  | Lleno 

Nu | T1 T2 | B1 B2 | Estado 
0  | 0  0  | 1  1  | Normal 
1  | 0  1  | 1  0  | B2 detenido 
2  | 1  0  | 0  1  | B1 detenido 
3  | 1  1  | 0  0  | Ambas detenidas 

[ALCANCE DEL PROYECTO] 


[PREGUNTA] 
 Envias voltaje a los dispositivos de salida pero, ¿y si realmente tiene un corto, cómo lo detectas?
 ¿Cúanta temperatura aguanta un motor? 
 ¿Detendras el motor por inercia o salto de arranque contrario? 
 ¿Se puede dar un caso de anomalia en la vida real, o lo haces por cumplir la tabla haciendo codigo innecesario?
 ¿Qué tal si hay un desague en el tinaco que lo impide llenarse y calienta las bombas?
 ¿Se puede hacer una detección promedio de cuánto tiempo tarde en llenarse el tinaco en el que esta instalado el sistema?
 ¿Detección de incendio?
 ¿Agua contaminada?
 ¿Pulse Width Modulation (PWM)?
 ¿Presupuesto bajo del cliente elimina codigo, instalación fisica o ambos?
 
[VERSION]
 Version actual:
 
 V1: 

[COMPONENTES] 
- DevKit ESP32 S2 
- Jumpers, Resistencias, LEDs
- Protoboard 
- Cable USB 
- Vaso de agua 
*/ 

// Librerias 
#include <stdio.h> 
#include <string.h>

#include "freertos/FreeRTOS.h" 
#include "freertos/timers.h" 
#include "freertos/task.h" 
#include "freertos/queue.h"

#include "driver/gpio.h" // Para controlar los pines del ESP32 

#include "esp_crt_bundle.h"
#include "mqtt_client.h"
#include "esp_log.h" // Para logging 

#include "esp_system.h" // Para funciones del sistema 
#include "esp_err.h" // Para manejo de errores 

// Estados 
#define Estado_Inicio       0 
#define Estado_N1           1
#define Estado_N2           2
#define Estado_N3           3
#define Estado_Stop         4
#define Estado_Anomalia     5
#define Estado_Error        6 
#define Estado_Emergencia   7 
#define Estado_Desconocido  8 

// Actuadores 
#define Motor_ON    1 
#define Motor_OFF   0 

#define Lamp_ON     1 
#define Lamp_OFF    0 

#define Buzzer_ON   1 
#define Buzzer_OFF  0 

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

// Entradas 
#define S_Nivel1  13  // Buzzer 
#define S_Nivel2  14  // Luz principal 
#define S_Nivel3  16  // Luz intermitente 

// Salidas 
#define Pin_LED 2  // LED interno 
#define Bomb1   21 // Bomba 1
#define Bomb2   22 // Bomba 2

#define L_Nivel1 25 
#define L_Nivel2 26
#define L_Nivel3 27

#define A_Buzzer 4
#define Buzzer1 32
#define Buzzer2 33

// Struct para mejorar organizacion tipo formulario 
struct IO { 

    // Sensores
    unsigned int nivel1; // Final de carrera abierto
    unsigned int nivel2; // Final de carrera cerrado
    unsigned int nivel3; // Fotocelda. Detecta obstaculos. 1 si llega al receptor, 0 si hay un objeto en medio.

    // Salidas
    unsigned int bomb1; 
    unsigned int bomb2; 

    unsigned int buzzer1;
    unsigned int buzzer2;
    unsigned int buzzer3;

    unsigned int led1;
    unsigned int led2;
    unsigned int led3;

    // Valor
    unsigned int temp1;
    unsigned int temp2;
} io; 

// Prototipo de funciones (para que el programa sepa con que va a trabajar)
void Func_Estado_Inicio (); 
void Func_Estado_Vacio (); 
void Func_Estado_Llenando (); 
void Anormalidad_Detectada (); 
void Func_Estado_Lleno (); 
void Func_Estado_Stop (); 
void Func_Estado_Error (); 
void Func_Estado_Desconocido (); 

// Extras 
void Anormalidad_Detectada (); 
void Cambio_Estado_Actual (); 
void Leer_Entradas (); 

// Variables globales
static int Estado_Actual = Estado_Inicio; // Static porque no cambian su valor 
static int Estado_Siguiente = Estado_Inicio; 
static int Estado_Anterior = Estado_Stop; 

//////////////////////////////////////// 
///////        INICIO MQTT      /////// 
////////////////////////////////////// 

// Prototipos
static void MQTT_Evento(void *handler_args, esp_event_base_t base, int32_t event_id, void *event_data);
void Procesar_Chat(char *mensaje);
void Procesar_Boton_Virtual(char *mensaje);
void Procesar_Control_Remoto_Virtual(char *mensaje);

// Configuración MQTT
#define MQTT_BROKER "broker.hivemq.com"
#define MQTT_PORT 1833
#define MQTT_CLIENT_ID "Porton"
#define MQTT_TOPIC_CHAT "Porton/Chat"
#define MQTT_TOPIC_BUTTON "Porton/Button"
#define MQTT_TOPIC_REMOTE "Porton/Remote"

// Handle del cliente MQTT
static esp_mqtt_client_handle_t mqtt_client = NULL;

// Buffer para mensajes recibidos
static char mqtt_rx_buffer[256];

void MQTT_Iniciar(void) {
    esp_mqtt_client_config_t mqtt_cfg = {
        .broker.address.uri = MQTT_BROKER,
        .broker.address.port = MQTT_PORT,
        .credentials.client_id = MQTT_CLIENT_ID,
    };
    
    mqtt_client = esp_mqtt_client_init(&mqtt_cfg);
    esp_mqtt_client_register_event(mqtt_client, ESP_EVENT_ANY_ID, MQTT_Evento, NULL);
    esp_mqtt_client_start(mqtt_client);
}

void MQTT_Enviar_Mensaje(const char *topic, const char *mensaje) {
    if (mqtt_client != NULL) {
        esp_mqtt_client_publish(mqtt_client, topic, mensaje, 0, 0, 0);
    }
}

void MQTT_Enviar_Estado(void) {
    
    char estado_msg[64];
    switch (Estado_Actual)
    {
        case Estado_N1:
            sprintf(estado_msg, "Nivel Bajo");        
            break;
        
        case Estado_N2:
            sprintf(estado_msg, "Nivel Medio");        
            break;

        case Estado_N3: 
            sprintf(estado_msg, "Nivel Alto");        
            break;

        case Estado_Stop:
            sprintf(estado_msg, "Bombas detenidas");        
            break;

        case Estado_Emergencia:
            sprintf(estado_msg, "¡EMERGENCIA!");        
            break;

        case Estado_Error:
            sprintf(estado_msg, "¡ERROR EN EL SISTEMA!");        
            break;
    
        case Estado_Desconocido:
            sprintf(estado_msg, "");        
            break;
        
        default:
            sprintf(estado_msg, "Inicializando sistema");        
            break;
    } 
    
    // Enviar a todos los topics
    MQTT_Enviar_Mensaje(MQTT_TOPIC_CHAT, estado_msg);
    MQTT_Enviar_Mensaje(MQTT_TOPIC_REMOTE, estado_msg);
} 

/////////////////////////////////////////
/////////        FIN MQTT      /////////
///////////////////////////////////////

void app_main() { 

    printf("Inicializando programa de bomba de agua...\n\n"); 
    
    MQTT_Iniciar();
    
    // Configuracion de entradas
    gpio_set_direction(S_Nivel1, GPIO_MODE_INPUT); // gpio_set_direction() para configurar como entrada o salida
    gpio_set_direction(S_Nivel2, GPIO_MODE_INPUT); 
    gpio_set_direction(S_Nivel3, GPIO_MODE_INPUT); 

    // Configuracion de salidas
    gpio_set_direction(Pin_LED, GPIO_MODE_OUTPUT); 
    gpio_set_direction(Bomb1,   GPIO_MODE_OUTPUT);
    gpio_set_direction(Bomb2,   GPIO_MODE_OUTPUT); 

    gpio_set_direction(L_Nivel1, GPIO_MODE_OUTPUT); 
    gpio_set_direction(L_Nivel2, GPIO_MODE_OUTPUT); 
    gpio_set_direction(L_Nivel3, GPIO_MODE_OUTPUT); 

    gpio_set_direction(Buzzer1,  GPIO_MODE_OUTPUT);
    gpio_set_direction(Buzzer2,  GPIO_MODE_OUTPUT);
    gpio_set_direction(A_Buzzer, GPIO_MODE_OUTPUT);

    gpio_set_level(Pin_LED, 1); 
    printf("LED azul Encendido. Sistema Inicializado"); 

    while(1) { // Void Loop 
        
        Leer_Entradas(); 
        Anormalidad_Detectada(); 
        Cambio_Estado_Actual(); 
        
        if (Estado_Siguiente != Estado_Actual) { 
            Estado_Anterior = Estado_Actual; 
            Estado_Actual = Estado_Siguiente; 
            MQTT_Enviar_Estado(); 
        }

        vTaskDelay (pdMS_TO_TICKS (10)); // milisegundos 
    } 
} 

void Leer_Entradas (){

    // Sensores 
    io.nivel1 = gpio_get_level(S_Nivel1); // gpio_get_level() para leer
    io.nivel2 = gpio_get_level(S_Nivel2); 
    io.nivel3 = gpio_get_level(S_Nivel3);  
}

void Func_Estado_Inicio () { 

    Estado_Actual = Estado_Inicio;

    io.bomb1 = Motor_OFF; gpio_set_level(Bomb1, Motor_OFF); 
    io.bomb2 = Motor_OFF; gpio_set_level(Bomb2, Motor_OFF); 

    // Emergencia
    else if (io.temp1 == 1 || io.temp2 == 1) { // Alta temperatura
        Estado_Siguiente = Estado_Emergencia;
    }

    // Anomalia 
    else if (io.nivel1 == 0 && io.nivel2 == 1 && io.nivel3 == 0) { 
        Estado_Siguiente = Estado_Anomalia;
    } 

    else if (io.nivel1 == 0 && io.nivel2 == 0 && io.nivel3 == 1) { 
        Estado_Siguiente = Estado_Anomalia;
    }

    else if (io.nivel1 == 1 && io.nivel2 == 0 && io.nivel3 == 1) { 
        Estado_Siguiente = Estado_Anomalia;
    }

    else if (io.nivel1 == 0 && io.nivel2 == 1 && io.nivel3 == 1){ 
        Estado_Siguiente = Estado_Anomalia;
    } 

    // Progresion
    if (io.nivel1 == 0 && io.nivel2 == 0 && io.nivel3 == 0) { // Empezar a llenar.
        Estado_Siguiente = Estado_N1;
    }

    if (io.nivel1 == 1 && io.nivel2 == 0 && io.nivel3 == 0) { // Solo nivel 1 encendido. 25%.
        Estado_Siguiente = Estado_N1;
    }

    else if (io.nivel1 == 1 && io.nivel2 == 1 && io.nivel3 == 0) { // Nivel 1 y 2 encendido. 50%.
        Estado_Siguiente = Estado_N2;
    }

    else if (io.nivel1 == 1 && io.nivel2 == 1 && io.nivel3 == 1){ // Todos los niveles encendidos. +75%.
        Estado_Siguiente = Estado_N3;
    } 
}

void Func_Estado_Vacio () {
    
    Estado_Actual = Estado_N1;
    
    io.bomb1 = Motor_ON; gpio_set_level(Bomb1, Motor_ON);
    io.bomb2 = Motor_ON; gpio_set_level(Bomb2, Motor_ON);

    io.led1 = Lamp_ON;  gpio_set_level(L_Nivel1, Lamp_ON); 
    io.led2 = Lamp_OFF; gpio_set_level(L_Nivel2, Lamp_OFF); 
    io.led3 = Lamp_OFF; gpio_set_level(L_Nivel3, Lamp_OFF); 

    io.buzzer1 = Buzzer_OFF; gpio_set_level(Buzzer1,  Buzzer_OFF);
    io.buzzer2 = Buzzer_OFF; gpio_set_level(Buzzer2,  Buzzer_OFF);
    io.buzzer3 = Buzzer_OFF; gpio_set_level(A_Buzzer, Buzzer_OFF);
}

void Func_Estado_Llenando () {

    Estado_Actual = Estado_N2; 

    io.bomb1 = Motor_ON; gpio_set_level(Bomb1, Motor_ON); 
    io.bomb2 = Motor_ON; gpio_set_level(Bomb2, Motor_ON); 

    io.led1 = Lamp_ON;  gpio_set_level(L_Nivel1, Lamp_ON); 
    io.led2 = Lamp_ON;  gpio_set_level(L_Nivel2, Lamp_ON); 
    io.led3 = Lamp_OFF; gpio_set_level(L_Nivel3, Lamp_OFF); 

    io.buzzer1 = Buzzer_OFF; gpio_set_level(Buzzer1, Buzzer_OFF); 
    io.buzzer2 = Buzzer_OFF; gpio_set_level(Buzzer2, Buzzer_OFF); 
    io.buzzer3 = Buzzer_OFF; gpio_set_level(A_Buzzer, Buzzer_OFF); 
}

void Func_Estado_Lleno () {

    Estado_Actual = Estado_N3; 

    io.bomb1 = Motor_OFF; gpio_set_level(Bomb1, Motor_OFF); 
    io.bomb2 = Motor_OFF; gpio_set_level(Bomb2, Motor_OFF); 

    io.led1 = Lamp_ON;  gpio_set_level(L_Nivel1, Lamp_ON); 
    io.led2 = Lamp_ON;  gpio_set_level(L_Nivel2, Lamp_ON); 
    io.led3 = Lamp_ON;  gpio_set_level(L_Nivel3, Lamp_ON); 

    io.buzzer1 = Buzzer_OFF; gpio_set_level(Buzzer1, Buzzer_OFF); 
    io.buzzer2 = Buzzer_OFF; gpio_set_level(Buzzer2, Buzzer_OFF); 
    io.buzzer3 = Buzzer_OFF; gpio_set_level(A_Buzzer, Buzzer_OFF); 
}

void Func_Estado_Stop () {
    
    Estado_Actual = Estado_Stop; 

    io.bomb1 = Motor_OFF; gpio_set_level(Bomb1, Motor_OFF); 
    io.bomb2 = Motor_OFF; gpio_set_level(Bomb2, Motor_OFF); 

    io.buzzer1 = Buzzer_OFF; gpio_set_level(Buzzer1, Buzzer_OFF); 
    io.buzzer2 = Buzzer_OFF; gpio_set_level(Buzzer2, Buzzer_OFF); 
    io.buzzer3 = Buzzer_OFF; gpio_set_level(A_Buzzer, Buzzer_OFF); 
}

void Func_Estado_Emergencia () {

    Estado_Actual = Estado_Emergencia;

    if (io.temp1 == 1 && io.temp2 == 1){ // Ambas bombas

        io.bomb1 = Motor_OFF; gpio_set_level(Bomb1, Motor_OFF);
        io.bomb2 = Motor_OFF; gpio_set_level(Bomb2, Motor_OFF);

        io.buzzer1 = Buzzer_ON; gpio_set_level(Buzzer1, Buzzer_ON);
        io.buzzer2 = Buzzer_ON; gpio_set_level(Buzzer2, Buzzer_ON);
    }

    else if (io.temp1 == 1 && (io.bomb2 == 1 && io.buzzer2 == 0)){ // Bomba 1
        
        io.bomb1 = Motor_OFF; gpio_set_level(Bomb1, Motor_OFF);
        io.bomb2 = Motor_ON; gpio_set_level(Bomb2, Motor_ON);

        io.buzzer1 = Buzzer_ON; gpio_set_level(Buzzer1, Buzzer_ON);
        io.buzzer2 = Buzzer_OFF; gpio_set_level(Buzzer2, Buzzer_OFF);
    } 

    else if ((io.bomb1 == 1 && io.buzzer1 == 0) && io.temp2 == 1){ // Bomba 2

        io.bomb1 = Motor_ON; gpio_set_level(Bomb1, Motor_ON);
        io.bomb2 = Motor_OFF; gpio_set_level(Bomb2, Motor_OFF);

        io.buzzer1 = Buzzer_OFF; gpio_set_level(Buzzer1, Buzzer_OFF);
        io.buzzer2 = Buzzer_ON; gpio_set_level(Buzzer2, Buzzer_ON);
    } 

    else {
        Estado_Siguiente = Estado_Inicio;
    }
}

void Anormalidad_Detectada () {

    /*
    ¿Error o emergencia?

    ¿Es PELIGRO INMINENTE para PERSONAS? ¿Riesgo de INCENDIO, ELECTROCUCIÓN, ATRAPAMIENTO?
    Entonces EMERGENCIA.

    ¿Es solo FALLO DEL EQUIPO? ¿El sistema puede parar SUAVEMENTE?
    Entonces ERROR.
    */

    Estado_Actual = Estado_Anomalia;

    void Detener () {
        io.bomb1 = Motor_OFF; gpio_set_level(Bomb1, Motor_OFF);
        io.bomb2 = Motor_OFF; gpio_set_level(Bomb2, Motor_OFF);

        io.buzzer1 = Buzzer_OFF; gpio_set_level(Buzzer1, Buzzer_OFF); 
        io.buzzer2 = Buzzer_OFF; gpio_set_level(Buzzer2, Buzzer_OFF); 
        io.buzzer3 = Buzzer_ON; gpio_set_level(A_Buzzer, Buzzer_ON);
    };

    bool Anomalia = {
        io.nivel1 == 0 && io.nivel2 == 1 && io.nivel3 == 0 || 
        io.nivel1 == 0 && io.nivel2 == 0 && io.nivel3 == 1 || 
        io.nivel1 == 1 && io.nivel2 == 0 && io.nivel3 == 1 || 
        io.nivel1 == 0 && io.nivel2 == 1 && io.nivel3 == 1 || 
        io.nivel1 == 0 && io.nivel2 == 1 && io.nivel3 == 0
    }; 

    if (Anomalia == true) {
        Detener();
    }
} 

void Cambio_Estado_Actual() { 

    switch (Estado_Actual)
    {
        case Estado_N1:
            Func_Estado_Vacio();
        break;
        
        case Estado_N2:
            Func_Estado_Llenando();
        break;

        case Estado_N3: 
            Func_Estado_Lleno();
        break;

        case Estado_Stop:
            Func_Estado_Stop();
        break;

        case Estado_Emergencia:
            Func_Estado_Emergencia();
        break;

        case Estado_Error:
            Func_Estado_Error();
        break;
    
        case Estado_Desconocido:
            Func_Estado_Desconocido();
        break;
        
        default:
            Func_Estado_Inicio();
        break;
    } 
}