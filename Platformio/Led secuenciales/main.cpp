/* 
Proyecto: Leds en secuencia

Placa: ESP32 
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

// Pines 
#define LEDi 2 // LED interno del ESP32 (opcional)

#define LED1 4 
#define LED2 5 
#define LED3 13 
#define LED4 14 
#define LED5 15 
#define LED6 18 

int tiempo = 500; 

void encender (); 
void apagar (); 

void setup() { 

  // Inicialización de pines 
  pinMode(LED1, OUTPUT); 
  pinMode(LED2, OUTPUT); 
  pinMode(LED3, OUTPUT); 
  pinMode(LED4, OUTPUT); 
  pinMode(LED5, OUTPUT); 
  pinMode(LED6, OUTPUT); 

  pinMode(LEDi, OUTPUT); 
  digitalWrite(LEDi, HIGH);

  Serial.begin(115200); // Comunicación serial 
}

void loop() { 
  
  encender(); 
  apagar(); 
} 

void encender (){

  digitalWrite(LED1, HIGH); delay(tiempo); digitalWrite(LED1, LOW);

  digitalWrite(LED2, HIGH); delay(tiempo); digitalWrite(LED2, LOW);

  digitalWrite(LED3, HIGH); delay(tiempo); digitalWrite(LED3, LOW);

  digitalWrite(LED4, HIGH); delay(tiempo); digitalWrite(LED4, LOW);

  digitalWrite(LED5, HIGH); delay(tiempo); digitalWrite(LED5, LOW);

  digitalWrite(LED6, HIGH); delay(tiempo); digitalWrite(LED6, LOW);
}

void apagar (){

  digitalWrite(LED6, HIGH);  delay(tiempo);  digitalWrite(LED6, LOW); 

  digitalWrite(LED5, HIGH); delay(tiempo); digitalWrite(LED5, LOW); 

  digitalWrite(LED4, HIGH); delay(tiempo); digitalWrite(LED4, LOW); 

  digitalWrite(LED3, HIGH); delay(tiempo); digitalWrite(LED3, LOW); 

  digitalWrite(LED2, HIGH); delay(tiempo); digitalWrite(LED2, LOW); 

  digitalWrite(LED1, HIGH); delay(tiempo); digitalWrite(LED1, LOW); 
}
