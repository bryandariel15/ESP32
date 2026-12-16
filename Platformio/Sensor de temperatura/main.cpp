/*
Proyecto: Sensor de temperatura 
Placa: ESP32 

Un sensor de temperatura tipico es el LM35 (10 mV / °C). 
Otros sensores de temperatura son las resistencias NTC y PTC. 
*/ 

#include <Arduino.h> 

///////////////////////////////////// 
/// Pines, Variables y Funciones /// 
/////////////////////////////////// 
/*
- Pines que no deberia usar 
  UART: 1, 3 
  Flash externo: 6-11 
  No existen fisicamente: 20, 24, 28-31 

Pines disponibles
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
#define sensorT  32 // ADC1 (32,33,34,35,36,39) - funciona con WiFi activo
#define LED       2 // LED interno del ESP32
#define AlertaLED 4 // LED de alerta por umbral

float voltaje = 0;
float temperatura = 0;
const float UMBRAL = 30.0; // °C para encender LED de alerta

void setup() {
  
  pinMode(sensorT, INPUT);
  pinMode(AlertaLED, OUTPUT);

  pinMode(LED, OUTPUT); 

  digitalWrite(LED, HIGH); 
  
  // Inicializacion de pines
  Serial.begin(115200); 
  analogReadResolution(10); // Para configurar la resolución del convertidor ADC (0-1023)
}

void loop() {

  voltaje = analogRead(sensorT)* (3.3 / 1023.0);
  temperatura = voltaje * 100.0;

  Serial.print("Temperatura: ");
  Serial.print(temperatura);
  Serial.println(" Cº");

  digitalWrite(AlertaLED, temperatura >= UMBRAL ? HIGH : LOW);

  delay(500);
} 
