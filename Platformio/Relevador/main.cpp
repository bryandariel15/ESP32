/* 
Proyecto: Relevador, Relay o Relé
Placa: ESP32 

Un relevador es un elemento electromecánico que funciona como un
interruptor, el cual puede controlar altos voltajes y grandes flujos de
corriente eléctrica a partir de una señal digital de baja potencia.
*/ 

#include <Arduino.h> 

//////////////////////////////////////
//// Pines, Variabes y Funciones ////
////////////////////////////////////

// Pines //
#define LDR 4
#define RLY 5

// Variables globales
int valorLDR = 0;

void setup() {
  // put your setup code here, to run once:
  
  // Inicializacion de pines
  Serial.begin(9600); 
  pinMode(RLY, OUTPUT);
}

void loop() {

  valorLDR = analogRead(LDR);
  Serial.println(valorLDR);

  if (valorLDR < 60) {
    digitalWrite(RLY, HIGH);
  }
  else {
    digitalWrite(RLY, LOW);
    delay(500);
  }
} 

/*
Si necesitas calibrar el programa: 
  Identifica el valor máximo y sustituye el que se encuentra en el 
  If que programaste por el inmediato superior a este.
*/
