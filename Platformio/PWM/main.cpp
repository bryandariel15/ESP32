/* 
Proyecto: Control de Motor DC mediante puente H
Placa: ESP32 

Usaremos el modulo de circuito L298 para el circuito integrado de Puente H
*/

#include <Arduino.h> 

///////////////////////////////////// 
/// Pines, Variables y Funciones /// 
/////////////////////////////////// 

// Pines 
#define pinN1 12
#define pinN2 13
#define pinENA 14

// Variables globales 

void setup() { 

  // Inicialización de variables 
  analogWrite(pinENA, 0); 
  pinMode(pinIN1, OUTPUT); 
  pinMode(pinIN2, OUTPUT); 
  Serial.begin(115200); // Comunicación serial 
}

void loop() {

  for (int velocidad = 0; velocidad <= 255; velocidad += 5) {
    digitalWrite(pinN1, HIGH);
    digitalWrite(pinN2, LOW);
    digitalWrite(pinENA, velocidad);
    delay(50);
  }
  digitalWrite(pinN1, LOW);
  analogWrite(pinENA, 0);
  delay(2000);

  for (int velocidad = 0; velocidad <= 255; velocidad += 5) {
    digitalWrite(pinN1, LOW);
    digitalWrite(pinN2, HIGH);
    digitalWrite(pinENA, velocidad);
    delay(50);
  }
  digitalWrite(pinN1, LOW);
  analogWrite(pinENA, 0);
  delay(2000);
}
