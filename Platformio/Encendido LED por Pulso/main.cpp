/* 
Nombre del proyecto: Encendido LED por Pulso 
Placa: ESP32 

Usaremos un botón pulsador para controlar el apagado y encendido de un LED. 
*/ 

#include <Arduino.h> 

////////////////////
/// Pines ESP32 ///
//////////////////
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

#define boton1  5 
#define led1    4 
#define ledint  2 

/////////////////// 
//// Variabes //// 
///////////////// 

boolean valorLED1 = LOW; 
boolean estadoAnteriorBoton = HIGH; 

void setup() { 

  // Inicialización de variables
  pinMode(led1, OUTPUT); // Salida 
  pinMode(ledint, OUTPUT); 

  pinMode(boton1, INPUT_PULLUP); // Evita lecturas erroneas=

  digitalWrite(ledint, HIGH); 

  Serial.begin(9600); // Comunicación serial 
}

void loop() {

  boolean estadoBoton = digitalRead(boton1); 

  if (estadoBoton == LOW && estadoAnteriorBoton == HIGH) { 
    valorLED1 = !valorLED1; // Apaga o enciende segun el estado anterior 
    digitalWrite(led1, valorLED1); 
    delay(50); 
  } 
} 
