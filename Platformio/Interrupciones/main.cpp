/*
Proyecto: Interrupciones
Placa: ESP32 

En este caso utilizaremos las interrupciones:
- Low: para activar la interrupción cuando el estado de la señal es 0 lógico.
- Rising: para disparar la interrupción cuando la señal cambia del estado 0 lógico a 1 lógico.
- Falling: para que la activación sea cuando la señal cambia de estado 1 lógico a 0 lógico.
- Change: para que la interrupción se dispara en cualquier cambio de estado de la señal de entrada.
*/

#include <Arduino.h> 

//////////////////////////////////////
//// Pines, Variabes y Funciones ////
////////////////////////////////////

// Pines //
#define boton1 17
#define led1 30
#define led2 29
#define led3 28

void miInterrupcion();

void setup() {
  // put your setup code here, to run once:
  
  // Inicializacion de pines
  pinMode(boton1, INPUT);
  pinMode(led1, OUTPUT); 
  pinMode(led2, OUTPUT); 
  pinMode(led3, OUTPUT); 
  attachInterrupt(boton1, miInterrupcion, RISING) // No se usan '()' despues de la funcion
  Serial.begin(115200); 
}

void loop() {

  digitalWrite(led1, HIGH);
  delay(500);
  digitalWrite(led1, LOW);

  digitalWrite(led2, HIGH);
  delay(500);
  digitalWrite(led2, LOW);

  digitalWrite(led3, HIGH);
  delay(500);
  digitalWrite(led3, LOW);
}

void miInterrupcion (){

  digitalWrite(led1, HIGH);
  digitalWrite(led2, HIGH);
  digitalWrite(led3, HIGH);

  delay(1000);

  digitalWrite(led1, LOW);
  digitalWrite(led2, LOW);
  digitalWrite(led3, LOW);
}
