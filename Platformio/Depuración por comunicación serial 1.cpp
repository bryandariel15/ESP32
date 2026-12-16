/* 
Proyecto: Depuración por comunicación serial 1 
Placa: ESP32 

El monitor y el graficador serial son herramientas que pueden ser de
mucha utilidad al depurar algún programa.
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
#define pinButton1  4 
#define pinSensor1  5 
#define pinSensor2  5
#define pinAMotor1  5 
#define pinBMotor1  5 

void setup() { 

  // Inicialización de pines  
  pinMode(pinButton1, INPUT); // LOW cuando se presiona 
  pinMode(pinAMotor1, OUTPUT); // Salida 
  pinMode(pinBMotor1, OUTPUT);
  Serial.begin(9600); // Comunicación serial 

  // Espera adicional hasta que el monitor esté listo
  while (!Serial) {
  delay(10);
  }
}

void loop() { 
  // Accion 1 
  while (false) {
    // Codigo adicional


    Serial.println("Se ejecuto el ciclo while");
  } 
  Serial.println("Fin de la accion 1");

  // Accion 2 
  if(true) {
    // Codigo adicional
    Serial.println("Soy padre rico");
    
    Serial.println("Se ejecutó la funcion if");
  }
  else {
    // Codigo adicional
    Serial.println("Soy padre"); 

    Serial.println("Se ejecutó la funcion else");
  }

  Serial.println("Fin de la acción 2");
} 
