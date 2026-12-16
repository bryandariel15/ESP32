/*
Autor: Bryan Dariel Rondon Saldaña
Matricula: 2022-0368
Proyecto: Carrito control remoto
Placa: ESP32-S2

[QUÉ HAREMOS] 
Se nos pide diseñar un carrito control remoto con diferentes aplicaciones.
 Las 'aplicaciones' son todas las funciones adicionales que tiene el carrito, aparte de moverse.
  Algunos ejemplos de aplicaciones son: Claxón, luces intermitentes, sensor de proximidad, nivel de bateria, bocina, etc.
 Este proyecto será aprobado si al menos cumple con el movimiento completo del carrito: Adelante-atras, izquierda-derecha.
*/
//////////////////////////////////////////////
//        RemoteXY include library          //
//////////////////////////////////////////////

// you can enable debug logging to Serial at 115200
//#define REMOTEXY__DEBUGLOG    

// RemoteXY select connection mode and include library 

#include <Arduino.h>

#define REMOTEXY_MODE__WIFI_POINT

#include <WiFi.h>

// RemoteXY connection settings 
#define REMOTEXY_WIFI_SSID "RemoteXY"
#define REMOTEXY_WIFI_PASSWORD "12345678"
#define REMOTEXY_SERVER_PORT 6377
#define REMOTEXY_ACCESS_PASSWORD "1234"

#include <RemoteXY.h>

// RemoteXY GUI configuration  
#pragma pack(push, 1)  
uint8_t const PROGMEM RemoteXY_CONF_PROGMEM[] =   // 107 bytes V19 
  { 255,5,0,1,0,100,0,19,0,0,0,67,97,114,95,99,111,110,116,114,
  111,108,0,204,2,106,200,200,84,1,1,5,0,5,19,118,70,70,20,32,
  40,40,32,164,26,31,70,42,8,25,25,84,9,24,24,16,36,135,0,1,
  66,71,27,27,146,38,30,30,0,2,31,66,90,0,3,25,44,51,14,130,
  9,51,14,132,2,26,2,12,75,35,19,13,7,44,11,1,2,26,31,31,
  79,78,0,79,70,70,0 };

// this structure defines all the variables and events of your control interface 
struct {

    // input variables
  int8_t joystick_01_x; // from -100 to 100
  int8_t joystick_01_y; // from -100 to 100
  uint8_t Buzzer_1; // =1 if button pressed, else =0, from 0 to 1
  uint8_t IntCtrl_1; // from 0 to 4
  uint8_t Seguidor_1; // =1 if switch ON and =0 if OFF, from 0 to 1

    // output variables
  uint8_t led_01; // from 0 to 1

    // other variable
  uint8_t connect_flag;  // =1 if wire connected, else =0

} RemoteXY;   
#pragma pack(pop)

/////////////////////////////////////////////
//           END RemoteXY include          //
/////////////////////////////////////////////

////////////////////////////// 
//      Pines del ESP32    // 
//////////////////////////// 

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

#define LED 2 // Led interno del ESP32

// Puentes H

#define BridgeHUp_R 13 // HBUpAC (Puente H delantero horario)
#define BridgeHUp_L 26 // HBUpC (Puente H delantero antihorario)

#define BridgeHDown_R 4 // HBDownAC (Puente H trasero horario)
#define BridgeHDown_L 5 // HBDownC (Puente H trasero antihorario)

// Aplicación: Intermitente, Direccionales y Buzzer (IDB)

#define INT_R 18  // Intermitente lateral derecho (LLD)
#define INT_L 19  // Intermitente lateral izquierdo (LLI)
#define BZ1 21 // IDB3

// Luces delanteras y traseras 
#define LDT_1 23 // Delantera
#define LDT_2 25 // Traseras

#define Seguidor 22 // Seguidor de linea

////////////////////////////////////////////////
//           Variables y Funciones            //
////////////////////////////////////////////////

// Variables //
int JoystickY = 0; 
int JoystickX = 0; 
int BuzzerButton = RemoteXY.Buzzer_1 = 0; 
int IntSelector = RemoteXY.IntCtrl_1 = 0; 
int SeguidorSwitch = RemoteXY.Seguidor_1 = 0; 

// Variables globales para mantener el estado entre llamadas
int ultimoEstadoY = 0; 
int ultimoEstadoX = 0; 

// Funciones del carrito // 
void ConexionESP (); // Mediante el led interno, confirma la conexion del mando al ESP32 
void HBridge (); // // Maipular el voltaje que reciben los Puente H, permitiendo el movimiento del carrito
void LDT (); // Luces delanteras y traseras automaticas 
void Intermitentes(); // Control de las intermitentes 
void Claxon (); // Control del claxon 
void Follower (); // Seguidor de linea 

///////////////////////////////////
//           Codigo              //
///////////////////////////////////

void setup() { // Solo ejecuta una vez el comando, no actualiza valores

  Serial.begin(115200);  // Inicializar la comunicación serial. ¡NO TOCAR!

  // Inicialización de pines //
  // Pines de salida
  pinMode(LED, OUTPUT);

  pinMode(BridgeHUp_R, OUTPUT);
  pinMode(BridgeHUp_L, OUTPUT);
  pinMode(BridgeHDown_L, OUTPUT);
  pinMode(BridgeHDown_R, OUTPUT);

  pinMode(INT_R, OUTPUT);
  pinMode(INT_L, OUTPUT);
  pinMode(BZ1, OUTPUT);
  
  pinMode(LDT_1, OUTPUT);
  pinMode(LDT_2, OUTPUT);

  pinMode(Seguidor, OUTPUT);

  RemoteXY_Init(); // Inicializa la conexión WiFi del RemoteXY
}

void loop() { // Se mantiene ejecutando el comando hasta que se acabe, ¡Cuidado con los bucles!

  RemoteXY_Handler(); // Actualiza los valores de RemoteXY. ¡NO TOCAR!
  // do not call delay(), use instead RemoteXY_delay()

  ConexionESP(); 
  HBridge(); 
  Intermitentes();
  Claxon(); 
  Follower(); // Aplicacion del seguidor de linea

  delay (50);
}

void ConexionESP () {

  /* Funcion para controlar el led interno del ESP32.
  
    Una vez conectado correctamente el mando al ESP32,
    este encendera su led interno. 
  */

  static int estadoAnteriorConexion = 0;  // Almacena el estado anterior de conexión

  // Solo ejecuta acciones si hay un cambio de estado
  if (RemoteXY.connect_flag != estadoAnteriorConexion) {

    if (RemoteXY.connect_flag == 1) {
    // Dispositivo conectado
    RemoteXY.led_01 = 1;
    digitalWrite(LED, HIGH);
    Serial.println("El dispositivo se ha conectado correctamente al ESP32.");

  } else 

  {
    // Dispositivo desconectado
    RemoteXY.led_01 = 0;
    digitalWrite(LED, LOW);
    Serial.println("El dispositivo ha perdido la conexión del ESP32.");
    }

    // Actualiza el estado anterior con el nuevo estado
    estadoAnteriorConexion = RemoteXY.connect_flag;
  }
}

void HBridge() {

  /* Funcion para controlar el movimiento del carrito mediante el puente H.

    Usaremos un Joystick, y dependiendo de la ubicacion de este
    enviara voltaje a diferentes pines del ESP32.
  */
   
  // Actualizar valores del joystick (esto debería hacerse en el loop principal)
  JoystickY = RemoteXY.joystick_01_y;
  JoystickX = RemoteXY.joystick_01_x;

  // Detección de movimiento en eje Y
  if (JoystickY > 20 && ultimoEstadoY != 1) {
    // Adelante
    Serial.print("La coordenada de JoystickY es: ");
    Serial.println(JoystickY);

    digitalWrite(BridgeHDown_R, HIGH); 
    digitalWrite(BridgeHUp_R, HIGH);
    digitalWrite(BridgeHUp_L, LOW);
    digitalWrite(BridgeHDown_L, LOW);

    digitalWrite(LDT_1, HIGH);
    digitalWrite(LDT_2, LOW);

    ultimoEstadoY = 1;  // Estado: adelante
  }
  else if (JoystickY < -20 && ultimoEstadoY != 2) {
    // Retroceso
    Serial.print("La coordenada de JoystickY es: ");
    Serial.println(JoystickY);

    digitalWrite(BridgeHUp_L, HIGH);
    digitalWrite(BridgeHDown_L, HIGH);
    digitalWrite(BridgeHUp_R, LOW); 
    digitalWrite(BridgeHDown_R, LOW);

    digitalWrite(LDT_1, LOW);
    digitalWrite(LDT_2, HIGH);

    ultimoEstadoY = 2;  // Estado: atrás
  }
  else if (JoystickY >= -20 && JoystickY <= 20 && ultimoEstadoY != 0) {
    // Detener (zona muerta en el centro)
    if (ultimoEstadoY != 0) {  // Solo imprimir si había movimiento previo
      Serial.println("El joystick ha dejado de moverse en Y");
    }

    // Solo detener si no hay movimiento en X
    if (JoystickX >= -20 && JoystickX <= 20) {
      digitalWrite(BridgeHUp_R, LOW);
      digitalWrite(BridgeHUp_L, LOW);
      digitalWrite(BridgeHDown_R, LOW);
      digitalWrite(BridgeHDown_L, LOW);
    }

    ultimoEstadoY = 0;  // Estado: detenido
  }

  // Detección de movimiento en eje X (giros)
  if (JoystickX > 20 && ultimoEstadoX != 1) {
    // Hacia la derecha
    Serial.print("La coordenada de JoystickX es: ");
    Serial.println(JoystickX);

    digitalWrite(BridgeHUp_L, HIGH);
    digitalWrite(BridgeHDown_R, HIGH);
    digitalWrite(BridgeHUp_R, LOW);
    digitalWrite(BridgeHDown_L, LOW);

    ultimoEstadoX = 1;  // Estado: derecha
  }
  else if (JoystickX < -20 && ultimoEstadoX != 2) {
    // Hacia la izquierda
    Serial.print("La coordenada de JoystickX es: ");
    Serial.println(JoystickX);

    digitalWrite(BridgeHDown_L, HIGH);
    digitalWrite(BridgeHUp_R, HIGH);  // Corregí esto - probablemente querías HIGH
    digitalWrite(BridgeHDown_R, LOW);
    digitalWrite(BridgeHUp_L, LOW);

    ultimoEstadoX = 2;  // Estado: izquierda
  }
  else if (JoystickX >= -20 && JoystickX <= 20 && ultimoEstadoX != 0) {
    // Detener giro (zona muerta en el centro)
    if (ultimoEstadoX != 0) {  // Solo imprimir si había giro previo
      Serial.println("El joystick ha dejado de girar en X");
    }

    // Solo detener si no hay movimiento en Y
    if (JoystickY >= -20 && JoystickY <= 20) {
      digitalWrite(BridgeHUp_R, LOW);
      digitalWrite(BridgeHUp_L, LOW);
      digitalWrite(BridgeHDown_R, LOW);
      digitalWrite(BridgeHDown_L, LOW);
    }

    ultimoEstadoX = 0;  // Estado: sin giro
  }
}

void Intermitentes() {

  /* Funcion para controlar las intermitentes 

  Usaremos un selector que contara cuatro opciones: 
    1.Apagado 2.Izquierda 3.Ambos 4.Derecha 
  */

  IntSelector = RemoteXY.IntCtrl_1;

  static int ultimoEstado = -1; // Variables para control de prints

  // Evitar spam de prints
  if (ultimoEstado == IntSelector) {
    return; // Salir si es el mismo estado
  }

  // Actualizar el último estado
  ultimoEstado = IntSelector;

  // Selector de intermitentes
  switch (IntSelector) {
    case 0: // Apagado
      digitalWrite(INT_L, LOW);
      digitalWrite(INT_R, LOW);
      Serial.println("Las intermitentes estan apagadas.");
      break;

    case 1: // Intermitente izquierdo
      digitalWrite(INT_L, HIGH);
      digitalWrite(INT_R, LOW);
      Serial.println("Las intermitentes izquierdas han sido activadas.");
      break;

    case 2: // Ambos (warning)
      digitalWrite(INT_L, HIGH);
      digitalWrite(INT_R, HIGH);
      Serial.println("Ambas intermitentes han sido activadas.");
      break;

    case 3: // Intermitente derecho
      digitalWrite(INT_L, LOW);
      digitalWrite(INT_R, HIGH);
      Serial.println("Las intermitentes derechas han sido activadas.");
      break;

    case 4: // Modo prueba
      // Solo enviar voltaje sin prints repetitivos
      digitalWrite(INT_L, HIGH);
      digitalWrite(INT_R, HIGH);
      Serial.println("Probando intermitentes");
      break;

    default:
      // Opcional: apagar todo si recibe un valor no válido
      digitalWrite(INT_L, LOW);
      digitalWrite(INT_R, LOW);
      Serial.println("Estado no valido. Intermitentes apagados.");
      break;
  }
}

void Claxon () {
  
  /* Funcion para controlar el claxon
  
  Usaremos un boton que debemos mantener presionado manualmente para activar el claxon.
  */

  BuzzerButton = RemoteXY.Buzzer_1;

  static int ultimoEstadoBuzzer = LOW; // Variable estática para el estado anterior

  // Solo procesar si el estado ha cambiado (evita procesamiento innecesario)
  if (BuzzerButton == ultimoEstadoBuzzer) {
    return; // No hay cambio de estado, salir de la función
  }

  ultimoEstadoBuzzer = BuzzerButton; // Actualizar el estado

  // Control del buzzer según el nuevo estado
  if (BuzzerButton == 1) {
    // Botón presionado
    digitalWrite(BZ1, HIGH);
    Serial.println("¡Claxon activado!");
  } else {
    // Botón liberado
    digitalWrite(BZ1, LOW);
    Serial.println("Claxon desactivado.");
  }
}

void Follower () {

 /* Funcion Seguidor de Linea

    Usaraemos un boton para activar/desactivar el seguidor de linea
      Unicamente cambiara al retonar el pulso
  */
 
  SeguidorSwitch = RemoteXY.Seguidor_1;

  static bool ultimoEstado = false;   // Variable estática para recordar el último estado

  bool estadoActual = (SeguidorSwitch == 1);   // Leer el estado actual del interruptor

  if (estadoActual == ultimoEstado) {  // Si no hay cambio, retornar sin hacer nada
    return;
  }

  ultimoEstado = estadoActual;   // Actualizar el estado registrado

  // Activar o desactivar según el nuevo estado
  if (estadoActual) {
    digitalWrite(Seguidor, HIGH);  // Asume que PIN_SEGUIDOR está definido
    Serial.println("Seguidor de línea: ACTIVADO");
  } else {
    digitalWrite(Seguidor, LOW);
    Serial.println("Seguidor de línea: DESACTIVADO");
  }
}
