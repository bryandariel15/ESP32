/*
Proyecto: Lecturas de analogicas
Placa: ESP32

  - Señal Digital (Binarios): 0 y 1.
  - Señal analogica: Ints y Flotantes.

Diseñaremos un programa con el cual se controla la frecuencia de apagado y encendido de un LED 
  a partir de un potenciómetro. Usaremos la funcion AnalogRead().
*/ 

#include <Arduino.h>

//////////////////////////
/// Variabes y Pines ////
////////////////////////

// Pines //
#define ledint 2
#define pot    25 // Pin central del potenciometro. Las otras dos terminales van a VCC y GND.
#define led    26

// Variables gloables //
int valorPot = 0; // Almacena el valor del potenciometro

void setup() {

  // Inicializacion de pines 
  pinMode(led, OUTPUT); 
  // No es necesario inicializar las entradas analogicas
  
  pinMode(ledint, OUTPUT);
  digitalWrite(ledint, HIGH);
  
  Serial.begin(115200); 
}

void loop() {
  
  valorPot = analogRead(pot); // Lee el valor del potenciometro 
  Serial.print("Valor del potenciometro: ");
  Serial.println(valorPot);
  digitalWrite(led, HIGH);
  delay(valorPot);
  digitalWrite(led, LOW);
  delay(valorPot);
}

// Podemos verificar la frecuencia del potenciometro en el Serial Plotter.
// Debes comentar los print strings
