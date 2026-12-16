/* 
//////////////////////////////////////////////////////
// Esto lo ejecutamos usando ESP-IDF (Espressif) //// 
////////////////////////////////////////////////////  

Autor: Bryan Dariel Rondon Saldaña
Matricula: 2022-0368 
Proyecto: Portón Automatico
Placa: ESP32-S2

[ Maquina de estado para un portón eléctrico automático (FSM)] 
0. Inicio/Reset: Estado de inicio. Modo seguro.  
1. Abierto: Porton abierto. 
2. Cerrado: Porton cerrado. 
3. Abriendo: Transición de cerrado a abierto. 
4. Cerrando: Transición de abierto a cerrado. 
5. Stop: Detener transición. 
6. Desconocido: No se sabe el punto de inicio del sistema. 
7. Eror: Fallo en el sistema. 
8. Emergencia: Situación de peligro inminente. 

[ Variables ] 
- Limit Switch abierto, Limit Switch cerrado: Indicar si llego a un punto limite. 
- Temporizador: Para indicar fallos al cerrarse/abrir. 
- Fotocelda: En caso de detectar un objeto mientras se ejecute una acción. 
- Indicadores (Lampara) 
- Buzzer 

[TABLA DE VERDAD] (FALTAN LAS SALIDAS)
Nu | LA LC T  F  | MA MC B I | Estado 
0  | 0  0  0  0  | 0  0  0 0 | Inicio 
1  | 0  0  0  1  | 0  0  0 0 | ? (Solo FTC)
2  | 0  0  1  0  | 0  0  0 0 | ? (Solo Tempo)
3  | 0  0  1  1  | 0  0  0 0 | ? (FTC y Tempo)
4  | 0  1  0  0  | 0  0  0 0 | Cerrado 
5  | 0  1  0  1  | 0  0  0 0 | Abriendo 
6  | 0  1  1  0  | 0  0  0 0 | ? (Temporizador no deberia estar activo al ya estar cerrada) 
7  | 0  1  1  1  | 0  0  0 0 | ? (Cerrado y FTC?)
8  | 1  0  0  0  | 0  0  0 0 | Abierto
9  | 1  0  0  1  | 0  0  0 0 | Abierto > Cerrando
10 | 1  0  1  0  | 0  0  0 0 | Abierto > Cerrando
11 | 1  0  1  1  | 0  0  0 0 | ?
12 | 1  1  0  0  | 0  0  0 0 | Anomalia
13 | 1  1  0  1  | 0  0  0 0 | Anomalia
14 | 1  1  1  0  | 0  0  0 0 | Anomalia
15 | 1  1  1  1  | 0  0  0 0 | Anomalia

[ Controladores ] 
- Automático 
- Control Remoto (Botón cerrar (BC), Botón abrir (BA), Botón detener (Stop), Botón emergencia (BE)) 
- Botón de pulso multifuncional (PP) 
- MQTT (Control WiFi) 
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
#define Estado_Abierto      1 
#define Estado_Cerrado      2 
#define Estado_Abriendo     3 
#define Estado_Cerrando     4 
#define Estado_Desconocido  5 
#define Estado_Error        6 
#define Estado_Stop         7 
#define Estado_Emergencia   8 

#define Run_Time 180 // Tiempo de RT; 3 minutos 

// Actuadores 
#define Motor_ON    1 
#define Motor_OFF   0 
#define Lamp_ON     1 
#define Lamp_OFF    0 
#define Buzzer_ON   1 
#define Buzzer_OFF  0 

//////////////////////
// Pines del ESP32 // 
///////////////////// 
/*  
- Pines que no deberia usar
    Flash externo: 6-11
    UART: 1, 3
    No existen fisicamente: 20, 24, 28, 29, 30, 31

- Pines de funcion unica
    Solo entrada: 34-39
    Salida (recomendable): 2, 15

- Ojo
    Pin 0, 2, 12 y 15 presenta problemas en arranque del ESP32. No usar de inmediato.
    Pin 2 incluye encendido de LED interno. 
*/

// Salidas 
#define Pin_LED       2  // LED interno
#define Pin_MC        4  // Motor cerrar
#define Pin_MA        5  // Motor abrir
#define Pin_Buzzer    13  // Buzzer
#define Pin_Lamp      14  // Luz principal
#define Pin_Lamp_Int  16  // Luz intermitente

// Entradas 
#define Pin_FCA      17  // Final carrera abierto
#define Pin_FCC      18  // Final carrera cerrado
#define Pin_FTC      19  // Fotocelda
#define Pin_BC       21  // Botón cerrar
#define Pin_BA       22  // Botón abrir
#define Pin_BS       23  // Botón stop
#define Pin_BE       25  // Botón emergencia
#define Pin_PP       26  // Botón multifuncional

// Struct para mejorar organizacion tipo formulario 
struct IO { 

    // Sensores
    unsigned int fca; // Final de carrera abierto
    unsigned int fcc; // Final de carrera cerrado
    unsigned int ftc; // Fotocelda. Detecta obstaculos. 1 si llega al receptor, 0 si hay un objeto en medio.

    // Salidas
    unsigned int mc; // Motor cerrar
    unsigned int ma; // Motor abrir
    unsigned int lamp; // Indicador de luz apagado/encendido
    unsigned int lamp_int; // Lampara intermitente
    unsigned int buzzer; // Indicador sonoro

    // Controles
    unsigned int bc; // Botón control remoto cerrado
    unsigned int ba; // Botón control remoto abierto
    unsigned int bs; // Botón control remoto stop
    unsigned int be; // Botón control remoto emergencia
    unsigned int pp; // Botón multifuncional

} io; 

// Prototipo de funciones (para que el programa sepa con que va a trabajar)
void Func_Estado_Inicio ();
void Func_Estado_Abierto ();
void Func_Estado_Cerrado();
void Func_Estado_Abriendo ();
void Func_Estado_Cerrando ();
void Func_Estado_Stop ();
void Func_Estado_Error ();
void Func_Estado_Desconocido ();

// Controles 
void Timer_IO ();
void Control_Remoto ();
void Boton_PP ();

// Extras
void Anormalidad_Detectada ();
void Cambio_Estado_Actual ();
void Leer_Entradas ();

// Variables globales
static int Estado_Actual = Estado_Inicio; // Static porque no cambian su valor 
static int Estado_Siguiente = Estado_Inicio; 
static int Estado_Anterior = Estado_Stop; 

static int timer_abierto = 0;

//////////////////////////////////////// 
///////        INICIO MQTT      /////// 
////////////////////////////////////// 
/* 
    1- Control por chat.
    2- Boton_PP virtual
    3- Control_Remoto virtual 
*/ 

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
    
    switch (Estado_Actual) {

        case Estado_Abierto:
            sprintf(estado_msg, "Portón ABIERTO");
            break;
        case Estado_Cerrado:
            sprintf(estado_msg, "Portón CERRADO");
            break;
        case Estado_Abriendo:
            sprintf(estado_msg, "Portón ABRIENDO...");
            break;
        case Estado_Cerrando:
            sprintf(estado_msg, "Portón CERRANDO...");
            break;
        case Estado_Stop:
            sprintf(estado_msg, "Portón DETENIDO");
            break;
        case Estado_Emergencia:
            sprintf(estado_msg, "¡EMERGENCIA! Portón BLOQUEADO");
            break;
        default:
            sprintf(estado_msg, "Estado desconocido");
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

    printf("Inicializando programa de porton electrico...\n\n"); 
    
    MQTT_Iniciar();
    
    // Configuracion de entradas
    gpio_set_direction(Pin_FCA, GPIO_MODE_INPUT); // gpio_set_direction() para configurar como entrada o salida
    gpio_set_direction(Pin_FCC, GPIO_MODE_INPUT); 
    gpio_set_direction(Pin_FTC, GPIO_MODE_INPUT); 

    gpio_set_direction(Pin_BC, GPIO_MODE_INPUT); 
    gpio_set_direction(Pin_BA, GPIO_MODE_INPUT); 
    gpio_set_direction(Pin_BS, GPIO_MODE_INPUT); 
    gpio_set_direction(Pin_BE, GPIO_MODE_INPUT); 
    gpio_set_direction(Pin_PP, GPIO_MODE_INPUT); 

    // Configuracion de salidas
    gpio_set_direction(Pin_LED, GPIO_MODE_OUTPUT); 
    gpio_set_direction(Pin_MC, GPIO_MODE_OUTPUT);  
    gpio_set_direction(Pin_MA, GPIO_MODE_OUTPUT);  
    gpio_set_direction(Pin_Lamp, GPIO_MODE_OUTPUT); 
    gpio_set_direction(Pin_Lamp_Int, GPIO_MODE_OUTPUT); 
    gpio_set_direction(Pin_Buzzer, GPIO_MODE_OUTPUT); 
    
    gpio_set_level(Pin_LED, 1); 
    printf("LED azul Encendido. Sistema Inicializado"); 
    
    while(1) { // Void Loop 
        
        Leer_Entradas(); 
        Timer_IO();

        Anormalidad_Detectada(); 

        Control_Remoto(); 
        Boton_PP(); 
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
    io.fca = gpio_get_level(Pin_FCA); // gpio_get_level() para leer
    io.fcc = gpio_get_level(Pin_FCC); 
    io.ftc = gpio_get_level(Pin_FTC); 
    
    // Botones 
    io.bc = gpio_get_level(Pin_BC);
    io.ba = gpio_get_level(Pin_BA);
    io.bs = gpio_get_level(Pin_BS);
    io.be = gpio_get_level(Pin_BE);
    io.pp = gpio_get_level(Pin_PP);
}

void Timer_IO(void) {

    // Funcion para cerrar automaticamente el porton, si esta abierto

    if (Estado_Actual == Estado_Abierto) {
        timer_abierto++;
        if (timer_abierto >= (Run_Time * 100)) { // 10ms * 100 = 1s
            timer_abierto = 0;
            Estado_Siguiente = Estado_Cerrando;
        }
    } else {
        timer_abierto = 0;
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

    // Emergencias
    if (io.mc == Motor_ON && io.ma == Motor_ON){ 
        // Motores en via contraria. 
        printf("¡ALERTA! Motores estan encendidos - Cortocircuito posible.\n");
        Estado_Siguiente = Estado_Emergencia;
    }
    
    else if ((io.mc == Motor_ON || io.ma == Motor_ON) && io.ftc == 1){
        // Si detecta un objeto en medio y sigue.
        printf("¡ALERTA! Objeto detectado pero motor sigue - Persona podría ser herida.\n");
        Estado_Siguiente = Estado_Emergencia;
    }

    // Errores 
    else if ((io.mc == Motor_ON && io.fcc == 1) 
          || (io.ma == Motor_ON && io.fca == 1)) {
        // Porton no se detiene al llegar a la pared. 
        printf("Error: Motor forzando contra final de carrera - Sobrecalentamiento\n");
        Estado_Siguiente = Estado_Error;
    }

    else if (io.fca == 1 && io.fcc == 1){
        // Error de Limit Switch 
        printf("Error: Ambos finales de carrera activos - Cableado defectuoso\n");
        Estado_Siguiente = Estado_Error;
    }

    else if ((io.mc == Motor_ON || io.ma == Motor_ON) 
         && (Estado_Actual != Estado_Abriendo && Estado_Actual != Estado_Cerrando)){
        // No se sabe donde esta la puerta 
        printf("Error: Motor encendido en estado %d (debería estar apagado)\n", Estado_Actual);
        Estado_Siguiente = Estado_Error;
    }

    // Tiempo excedido (Falta)
}

void Func_Estado_Desconocido () {
    
    printf("¡Estado desconocido! Determinando posición...\n");

    io.mc = Motor_OFF; gpio_set_level(Pin_MC, Motor_OFF);
    io.ma = Motor_OFF; gpio_set_level(Pin_MA, Motor_OFF);
    io.buzzer = Buzzer_OFF; gpio_set_level(Pin_Buzzer, Buzzer_OFF); 
    io.lamp = Lamp_ON; gpio_set_level(Pin_Lamp, Lamp_ON); // gpio_set_level() para escribir (0V o 3.3V)
    io.lamp_int = Lamp_OFF; gpio_set_level(Pin_Lamp_Int, Lamp_OFF);

    // Verificar si esta en cerrado o abierto
    if (io.fcc == 1){
        Estado_Siguiente = Estado_Cerrado;
    }
    
    else if (io.fca == 1){
        Estado_Siguiente = Estado_Abierto;
    }
    
    else if (io.fcc == 0 && io.fca == 0)
    {
        printf("Detectado: A MEDIO CAMINO\n");
        
        // Intentar determinar dirección moviendo un poco

        printf("Intentando mover hacia CERRAR...\n");

        io.mc = Motor_ON; gpio_set_level(Pin_MC, Motor_ON);

        vTaskDelay(pdMS_TO_TICKS(1000));  // 1 segundo

        io.mc = Motor_OFF; gpio_set_level(Pin_MC, Motor_OFF);

        if (io.fcc == 1) {
            printf("¡Encontrado final CERRADO!\n");
            Estado_Siguiente = Estado_Cerrado;
            return;
        }

        printf("Intentando mover hacia ABRIR (1 seg)...\n");
        io.ma = Motor_ON; gpio_set_level(Pin_MA, Motor_ON);

        vTaskDelay(pdMS_TO_TICKS(1000));  // 1 segundo

        io.ma = Motor_OFF; gpio_set_level(Pin_MA, Motor_OFF);

        if (io.fca == 1) {
            printf("¡Encontrado final ABIERTO!\n");
            Estado_Siguiente = Estado_Abierto;
            return;
        }
        
        // Si no encontró ningún final después de mover
        printf("No se pudo determinar posición exacta\n");
        Estado_Siguiente = Estado_Stop;
        return;
    }
}

void Func_Estado_Error () {

    Estado_Actual = Estado_Error;

    io.mc = Motor_OFF; gpio_set_level(Pin_MC, Motor_OFF);
    io.ma = Motor_OFF; gpio_set_level(Pin_MA, Motor_OFF);
    io.lamp = Lamp_ON; gpio_set_level(Pin_Lamp, Lamp_ON);
    io.lamp_int = Lamp_OFF; gpio_set_level(Pin_Lamp_Int, Lamp_OFF);

    static int timer_error = 0;
    timer_error++;

    if (timer_error >= 150) {  // 150 * 10ms = 1.5 segundos
        timer_error = 0;
        io.buzzer = !io.buzzer;
        gpio_set_level(Pin_Buzzer, io.buzzer);
    }
    
    // Salir del error solo con acción específica
    if (io.pp == 1) {  // Botón multifunción para reset
        Estado_Siguiente = Estado_Inicio;
    }
}

void Func_Estado_Emergencia () {

    Estado_Actual = Estado_Emergencia;

    io.mc = Motor_OFF; gpio_set_level(Pin_MC, Motor_OFF);
    io.ma = Motor_OFF; gpio_set_level(Pin_MA, Motor_OFF);
    io.lamp = Lamp_ON; gpio_set_level(Pin_Lamp, Lamp_ON);
    io.lamp_int = Lamp_OFF; gpio_set_level(Pin_Lamp_Int, Lamp_OFF);
    io.buzzer = Buzzer_ON; gpio_set_level(Pin_Buzzer, Buzzer_ON);
}

void Func_Estado_Stop () {
    
    Estado_Actual = Estado_Stop;

    io.mc = Motor_OFF; gpio_set_level(Pin_MC, Motor_OFF);
    io.ma = Motor_OFF; gpio_set_level(Pin_MA, Motor_OFF);
    io.buzzer = Buzzer_OFF; gpio_set_level(Pin_Buzzer ,Buzzer_OFF);
    io.mc = Motor_OFF; gpio_set_level(Pin_MC, Motor_OFF);
    io.lamp = Lamp_ON; gpio_set_level(Pin_Lamp, Lamp_ON);
    io.lamp_int = Lamp_OFF; gpio_set_level(Pin_Lamp_Int, Lamp_OFF)

    if (io.be == 1)
    {
        Estado_Siguiente = Estado_Emergencia;
    }
    
    else if (io.ba == 1){

        Estado_Siguiente = Estado_Abriendo;
    }

    else if (io.bc == 1){

        Estado_Siguiente = Estado_Cerrando;
    }

    else if ((io.mc == Motor_ON || io.ma == Motor_ON) && io.ftc == 0) {
        Estado_Siguiente = Estado_Emergencia;
    }
    
    else if (io.bs == 1) {

        printf("¡La puerta ya esta detenida!");
    }
}

void Func_Estado_Abierto () {

    Estado_Actual = Estado_Abierto; 
    
    io.mc = Motor_OFF; gpio_set_level(Pin_MC, Motor_OFF);
    io.ma = Motor_OFF; gpio_set_level(Pin_MA, Motor_OFF);
    io.buzzer = Buzzer_OFF; gpio_set_level(Pin_Buzzer, Buzzer_OFF);
    io.lamp = Lamp_ON; gpio_set_level(Pin_Lamp, Lamp_ON); 
    io.lamp_int = Lamp_OFF; gpio_set_level(Pin_Lamp, Lamp_OFF);
    
    if (io.be == 1)
    {
        Estado_Siguiente = Estado_Emergencia;
    }
    
    else if (io.ba == 1){

        printf("¡La puerta ya esta abierta!");
    }

    else if (io.bc == 1){

        Estado_Siguiente = Estado_Cerrando;
    }

    else if (io.bs == 1){
        
        printf("¡La puerta ya esta detenida!");
    }
}

void Func_Estado_Cerrado () { 
    
    Estado_Actual = Estado_Cerrado; 

    io.mc = Motor_OFF; gpio_set_level(Pin_MC, Motor_OFF);
    io.ma = Motor_OFF; gpio_set_level(Pin_MA, Motor_OFF); 
    io.buzzer = Buzzer_OFF; gpio_set_level(Pin_Buzzer, Motor_OFF);
    io.lamp = Lamp_ON; gpio_set_level(Pin_Lamp, Lamp_ON); 
    io.lamp_int = Lamp_OFF; gpio_set_level(Pin_Lamp_Int, Lamp_ON); 
    
    if (io.be == 1)
    {
        Estado_Siguiente = Estado_Emergencia;
    }
    
    else if (io.ba == 1){

        Estado_Siguiente = Estado_Abriendo;
    }

    else if (io.bc == 1){

        printf("¡La puerta ya esta cerrada!");
    }

    else if (io.bs == 1){
        
        printf("¡La puerta ya esta detenida!");

    }
}

void Func_Estado_Abriendo () { 
    
    Estado_Actual = Estado_Abriendo; 
    
    io.ma = Motor_ON; gpio_set_level(Pin_MA, Motor_ON); 
    io.mc = Motor_OFF; gpio_set_level(Pin_MC, Motor_OFF); 

    io.lamp = Lamp_ON; gpio_set_level(Pin_Lamp, Lamp_ON); 
    
    static int timer_luz = 0;
    timer_luz++;

    if (timer_luz >= 500) {  // 500 * 10ms = 5 segundos
        timer_luz = 0;
        io.lamp_int = !io.lamp_int; gpio_set_level(Pin_Lamp_Int, io.lamp_int);
    }
    
    if (io.ftc == 0 || io.be == 1) {
        // Detecta un objeto
        Estado_Siguiente = Estado_Emergencia;
    }
    else if (io.fca == 1) {
        // Llega al extremo abierto
        Estado_Siguiente = Estado_Abierto;
    }
    else if (io.bc == 1) {
        Estado_Siguiente = Estado_Cerrando;
    }
    else if (io.bs == 1) {
        Estado_Siguiente = Estado_Stop;
    }
}

void Func_Estado_Cerrando () {

    /* En este caso queremos que mientras la puerte se este cerrando, se produzca una intermitencia */
    Estado_Actual = Estado_Cerrando;

    io.mc = Motor_ON; gpio_set_level(Pin_MC, Motor_ON);
    io.ma = Motor_OFF; gpio_set_level(Pin_MA, Motor_OFF);
    io.lamp = Lamp_ON; gpio_set_level(Pin_Lamp, Lamp_ON); 

    static int timer_parpadeo = 0;
    timer_parpadeo++;

    if (timer_parpadeo >= 500) {  // 500 * 10ms = 5 segundos
        timer_parpadeo = 0;
        io.lamp_int = !io.lamp_int; gpio_set_level(Pin_Lamp_Int, io.lamp_int);
    }

    if (io.ftc == 0 || io.be == 1) {
        // Detecta un objeto
        Estado_Siguiente = Estado_Emergencia;
    }

    else if (io.fcc == 1) {
        Estado_Siguiente = Estado_Cerrado;
    }

    else if (io.ba == 1) {
        Estado_Siguiente = Estado_Abriendo;
    }

    else if (io.bs == 1) {
        Estado_Siguiente = Estado_Stop;
    }
}

void Func_Estado_Inicio () {

    Estado_Actual = Estado_Inicio;

    io.mc = Motor_OFF; gpio_set_level(Pin_MC, Motor_OFF);
    io.ma = Motor_OFF; gpio_set_level(Pin_MA, Motor_OFF);
    io.lamp = Lamp_OFF; gpio_set_level(Pin_Lamp, Lamp_OFF);
    io.lamp_int = Lamp_OFF; gpio_set_level(Pin_Lamp_Int, Lamp_OFF);
    io.buzzer = Buzzer_OFF; gpio_set_level(Pin_Buzzer, Buzzer_OFF);

    if (io.be == 1)
    {
        Estado_Siguiente = Estado_Emergencia;
    }
    
    else if (io.ba == 1 && io.fca == 0){

        Estado_Siguiente = Estado_Abriendo;
    }

    else if (io.ba == 1 && io.fca == 1){

        printf("¡La puerta ya esta abierta!");
    }

    else if (io.bc == 1 && io.fcc == 0){

        Estado_Siguiente = Estado_Cerrando;
    }

    else if (io.bc == 1 && io.fcc == 1){

        printf("¡La puerta ya esta cerrada!");
    }

    else if (io.bs == 1){
        
        printf("¡La puerta ya esta detenida!");
    }
}

void Cambio_Estado_Actual() { 

    switch (Estado_Actual)
    {
        case Estado_Emergencia:
        Func_Estado_Emergencia();
        break;

        case Estado_Error:
        Func_Estado_Error();
        break;

        case Estado_Abierto:
        Func_Estado_Abierto();
        break;
    
        case Estado_Cerrado:
        Func_Estado_Cerrado();
        break;
    
        case Estado_Abriendo:
        Func_Estado_Abriendo();
        break;
    
        case Estado_Cerrando:
        Func_Estado_Cerrando();
        break;
        
        case Estado_Stop:
        Func_Estado_Stop();
        break;
    
        case Estado_Desconocido:
        Func_Estado_Desconocido();
        break;
        
        default:
        Func_Estado_Inicio();
        break;
    } 
}

void Boton_PP (){

    /*
    Aquí se implementaría la lógica para el botón multifuncional o pulso-pulso.

    | Logica |
    Solo reacciona al presionar el boton (flanco subida)

    - Si esta en Estado_Cerrado, inicia a abrirse (Estado_Abriendo), hasta estar abierto (Estado_Abierto).
    - Si esta en Estado_Abierto, inicia a cerrarse (Estado_Cerrando), hasta estar cerrado (Estado_Cerrado). 
    - Si de casualidad el porton se esta cerrando o abriendo y se pulsa el boton, se detiene (Estado_Stop). 
    - Si esta detenido, y se pulsa nuevamente, empieza la accion contraria (abrirse a cerrarse, cerrarse a abrirse). 
    */ 
    
    static int ultimo_estado_pp = 0;  // Para detectar flanco

    // Detectar flanco de subida (0 -> 1)
    if (io.pp == 1 && ultimo_estado_pp == 0) { 
        
        switch (Estado_Actual) {
            case Estado_Cerrado:
                Estado_Siguiente = Estado_Abriendo;
                break;
                
            case Estado_Abierto:
                Estado_Siguiente = Estado_Cerrando;
                break;
                
            case Estado_Abriendo:
            case Estado_Cerrando:
                Estado_Siguiente = Estado_Stop;
                break;
                
            case Estado_Stop:
                Estado_Siguiente = (Estado_Anterior == Estado_Abriendo) ? 
                                    Estado_Cerrando : Estado_Abriendo;
                break;
        }
    }
    
    // Guardar estado actual para próximo ciclo
    ultimo_estado_pp = io.pp;
}

void Control_Remoto(){
    
    /*
    Control remoto que 4 botones: Abrir (io.ba), Cerrar (io.bc), Stop (io.bs), Emergencia (io.be).

    - Emergencia tiene máxima prioridad.
    - Stop funciona si se esta moviendo.
    */

    static unsigned int ultimo_be = 0;
    static unsigned int ultimo_bs = 0;
    static unsigned int ultimo_bc = 0;
    static unsigned int ultimo_ba = 0;
       
    if (io.be == 1 && ultimo_be == 0)
    {
        Estado_Siguiente = Estado_Emergencia;
        MQTT_Enviar_Estado();
    }

    else if (io.bs == 1 && ultimo_bs == 0)
    {
        if (Estado_Actual == Estado_Abriendo || Estado_Actual == Estado_Cerrando) 
        {
            Estado_Siguiente = Estado_Stop;
        }
    }

    else if (io.bc == 1 && ultimo_bc == 0)
    {    
        if (Estado_Actual == Estado_Abierto || Estado_Actual == Estado_Stop)
        {
            Estado_Siguiente = Estado_Cerrando;
        }
    }

    else if (io.ba == 1 && ultimo_ba == 0){
        
        if (Estado_Actual == Estado_Cerrado || Estado_Actual == Estado_Stop)
        {
            Estado_Siguiente = Estado_Abriendo;
        }
    }

    // Guardar estados para próximo ciclo
    ultimo_be = io.be;
    ultimo_bs = io.bs;
    ultimo_bc = io.bc;
    ultimo_ba = io.ba;
}

static void MQTT_Evento(void *handler_args, esp_event_base_t base, int32_t event_id, void *event_data) {
    esp_mqtt_event_handle_t event = event_data;
    
    switch (event_id) {
        case MQTT_EVENT_DATA:
            // Recibir mensaje
            memset(mqtt_rx_buffer, 0, sizeof(mqtt_rx_buffer));
            strncpy(mqtt_rx_buffer, event->data, event->data_len);
            
            // Procesar según topic
            if (strncmp(event->topic, MQTT_TOPIC_CHAT, event->topic_len) == 0) {
                Procesar_Chat(mqtt_rx_buffer);
            }
            else if (strncmp(event->topic, MQTT_TOPIC_BUTTON, event->topic_len) == 0) {
                Procesar_Boton_Virtual(mqtt_rx_buffer);
            }
            else if (strncmp(event->topic, MQTT_TOPIC_REMOTE, event->topic_len) == 0) {
                Procesar_Control_Remoto_Virtual(mqtt_rx_buffer);
            }
            break;
            
        case MQTT_EVENT_CONNECTED:
            // Suscribirse a topics al conectar
            esp_mqtt_client_subscribe(mqtt_client, MQTT_TOPIC_CHAT, 0);
            esp_mqtt_client_subscribe(mqtt_client, MQTT_TOPIC_BUTTON, 0);
            esp_mqtt_client_subscribe(mqtt_client, MQTT_TOPIC_REMOTE, 0);
            break;
    }
}

void Procesar_Chat(char *mensaje) {

    // Detener
    if (strstr(mensaje, "Detener") || 
        strstr(mensaje, "Detente") || 
        strstr(mensaje, "Para") || 
        strstr(mensaje, "Parar")) {
        
        if (Estado_Actual == Estado_Cerrando || Estado_Actual == Estado_Abriendo) {
            Estado_Siguiente = Estado_Stop;
            MQTT_Enviar_Mensaje(MQTT_TOPIC_CHAT, "Portón detenido");
        }
    }
    
    // Abrir
    else if (strstr(mensaje, "Abrir") || 
             strstr(mensaje, "Abrete") || 
             strstr(mensaje, "Abierto")) {
        
        if (Estado_Actual == Estado_Cerrado || 
            Estado_Actual == Estado_Stop || 
            Estado_Actual == Estado_Cerrando) {
            
            Estado_Siguiente = Estado_Abriendo;
            MQTT_Enviar_Mensaje(MQTT_TOPIC_CHAT, "Abriendo portón");
        }
        else {
            MQTT_Enviar_Mensaje(MQTT_TOPIC_CHAT, "No se puede abrir ahora");
        }
    }
    
    // Cerrar
    else if (strstr(mensaje, "Cierra") || 
             strstr(mensaje, "Cierrate") || 
             strstr(mensaje, "Cerrado") || 
             strstr(mensaje, "Cerrar")) {
        
        if (Estado_Actual == Estado_Abierto || 
            Estado_Actual == Estado_Stop || 
            Estado_Actual == Estado_Abriendo) {
            
            Estado_Siguiente = Estado_Cerrando;
            MQTT_Enviar_Mensaje(MQTT_TOPIC_CHAT, "Cerrando portón");
        }
        else {
            MQTT_Enviar_Mensaje(MQTT_TOPIC_CHAT, "No se puede cerrar ahora");
        }
    }
    
    // Respuesta por defecto
    else {
        MQTT_Enviar_Mensaje(MQTT_TOPIC_CHAT, "Comando no reconocido");
    }
}

void Procesar_Boton_Virtual(char *mensaje) {

    // Simular botón multifuncional
    if (strstr(mensaje, "Pulsar") || strstr(mensaje, "Click") || strstr(mensaje, "PP")) {
        
        // Misma lógica que Boton_PP()
        if (Estado_Actual == Estado_Cerrado) {
            Estado_Siguiente = Estado_Abriendo;
            MQTT_Enviar_Mensaje(MQTT_TOPIC_BUTTON, "Abriendo");
        }
        else if (Estado_Actual == Estado_Abierto) {
            Estado_Siguiente = Estado_Cerrando;
            MQTT_Enviar_Mensaje(MQTT_TOPIC_BUTTON, "Cerrando");
        }
        else if (Estado_Actual == Estado_Abriendo || Estado_Actual == Estado_Cerrando) {
            Estado_Siguiente = Estado_Stop;
            MQTT_Enviar_Mensaje(MQTT_TOPIC_BUTTON, "Detenido");
        }
        else if (Estado_Actual == Estado_Stop) {
            if (Estado_Anterior == Estado_Abriendo) {
                Estado_Siguiente = Estado_Cerrando;
            }
            else if (Estado_Anterior == Estado_Cerrando) {
                Estado_Siguiente = Estado_Abriendo;
            }
            MQTT_Enviar_Mensaje(MQTT_TOPIC_BUTTON, "Acción contraria");
        }
    }
}

void Procesar_Control_Remoto_Virtual(char *mensaje) {

    // Abrir
    if (strstr(mensaje, "Abrir") || strstr(mensaje, "Open")) {
        if (Estado_Actual == Estado_Cerrado || Estado_Actual == Estado_Stop) {
            Estado_Siguiente = Estado_Abriendo;
            MQTT_Enviar_Mensaje(MQTT_TOPIC_REMOTE, "Abriendo");
        }
    }
    
    // Cerrar
    else if (strstr(mensaje, "Cerrar") || strstr(mensaje, "Close")) {
        if (Estado_Actual == Estado_Abierto || Estado_Actual == Estado_Stop) {
            Estado_Siguiente = Estado_Cerrando;
            MQTT_Enviar_Mensaje(MQTT_TOPIC_REMOTE, "Cerrando");
        }
    }
    
    // Stop
    else if (strstr(mensaje, "Stop") || strstr(mensaje, "Parar")) {
        if (Estado_Actual == Estado_Abriendo || Estado_Actual == Estado_Cerrando) {
            Estado_Siguiente = Estado_Stop;
            MQTT_Enviar_Mensaje(MQTT_TOPIC_REMOTE, "Detenido");
        }
    }
    
    // Emergencia
    else if (strstr(mensaje, "Emergencia") || strstr(mensaje, "Emergency")) {
        Estado_Siguiente = Estado_Emergencia;
        MQTT_Enviar_Mensaje(MQTT_TOPIC_REMOTE, "¡EMERGENCIA ACTIVADA!");
    } 
} 