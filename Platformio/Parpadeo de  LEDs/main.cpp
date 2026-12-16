/*
Proyecto: Parpadeo de LEDs
Placa: ESP32 

Diseñaremos un programa, aprendiendo sobre el uso de funciones, 
En el que haremos parpadear 3 diferentes leds a diferentes velocidades

Recoremos que una funcion se compone de:

  TipodeDato NombreFuncion (parametros){
    Argumentos
  }
*/

#include <Arduino.h>

//////////////////////////////////////
//// Pines, Variabes y Funciones ////
////////////////////////////////////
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

// Pines // 
#define LedInt    2 
#define ledRojo   25 
#define ledVerde  26 
#define ledAzul   27 // Tambien puede ser amarillo o naranja 

// Funciones (prototipo) //
void miFuncion (int led, int tiempo); 

void setup() { 
  // put your setup code here, to run once:
  
  // Inicializacion de pines
  pinMode(ledRojo, OUTPUT); 
  pinMode(ledAzul, OUTPUT); 
  pinMode(ledVerde, OUTPUT); 

  pinMode(LedInt, OUTPUT); 
  digitalWrite(LedInt, HIGH); 

  Serial.begin(115200); 
}

void loop() { 
  miFuncion(ledRojo, 200);
  miFuncion(ledVerde, 500);
  miFuncion(ledAzul, 1000);
}

void miFuncion (int led, int tiempo) {
  for (int i = 0; i < 5; i++){
    digitalWrite(led, HIGH);
    delay(tiempo);
    digitalWrite(led, LOW);
    delay(tiempo);
  } 
} 
