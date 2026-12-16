/* 
Proyecto: Pull-Up y Pull-Down 
Placa: ESP32 

  - Pull-Up: Permanece en alto mientras el boton no se pulse. 
  - Pull-Down: Permanece en bajo mientras el boton no se pulse. 

Los microcontrolador cuentan con pines hechos para funciones, hay que buscarla en su pinmap. 
De lo contrario, hay que armar el circuito fisico. 
*/ 

#include <Arduino.h> 

////////////// 
/// Pines /// 
//////////// 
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
    □ Pin 2 incluye encendido de LED interno. 
    □ Pin 0, 2, 12 y 15 presenta problemas en arranque del ESP32. No usar de inmediato. 
    □ Del pin 0 al 33 tienen pullup/pulldown. Del 34-39, no.
*/ 

#define pinEntrada 32 

/////////////////
/// Variabes ///
///////////////

boolean flag  = false; // Bandera para detectar nuevo pulso 
float tiempoi = 0; // Tiempo inicio 
float tiempof = 0; // Tiempo final 

void setup() { 
  // put your setup code here, to run once: 
  pinMode(pinEntrada, INPUT_PULLUP); // LOW cuando se presiona 
  Serial.begin(9600); 
} 

void loop() { 
  // put your main code here, to run repeatedly:
  tiempoi = millis(); // Para obtener el valor actual en milisegundos

  while (digitalRead(pinEntrada) == LOW) {
    flag = true;
  }

  tiempof = millis();

  if (flag == true) { 

    tiempof = (tiempof - tiempoi) / 1000.0; // Tiempo qse mantuvo presionado 
    Serial.print("El boton se pulso: ");
    Serial.print(tiempof);
    Serial.println(" segundos."); 
    tiempof = 0;
    flag = false; // Regresa al valor original 
  }
} 
