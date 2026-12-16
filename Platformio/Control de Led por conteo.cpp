/* 
Proyecto: Control de Led por conteo 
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
#define ledPin    4 
#define buttonPin 5 

// Variables globales 
int buttonPushCounter = 1; // Contador de pulsos 
int buttonState = 0; // Almacena el estado actual del boton 
int lastButtonState = 0; // Almacena el estado anterior del boton 

void setup() { 
  
  delay(1000);
  
  // Inicialización de variables 
  pinMode(buttonPin, INPUT_PULLUP); // LOW cuando se presiona 
  pinMode(ledPin, OUTPUT); // Salida 
  Serial.begin(9600); // Comunicación serial 

  // Espera adicional hasta que el monitor esté listo
  while (!Serial) {
  delay(10);
  }
}

void loop() { 
 
  buttonState = digitalRead(buttonPin); // Actualiza el estado actual segun se presione el boton 

  if (buttonState != lastButtonState) { // Verifica diferencia de estado actual y anterior 
    if (buttonState == LOW) { // Verificar que es 1 
      buttonPushCounter++; // Suma 1 cada pulso 
      Serial.println("on"); // Indica el estado encendido 
      Serial.print("number of button pushes:  ");  
      Serial.println(buttonPushCounter); // Cuenta los pulsos
      delay(80); // Evitar rebotes entre
    }
    else { 
      Serial.println("off"); // Indica el estado apagado 
    }
  } 

  lastButtonState = buttonState; // El estado actual del boton pasa a estado anterior 

  if (buttonPushCounter % 4 == 0) { // Enciende el led en multiplos de 4 
    digitalWrite(ledPin, HIGH); // Enciende LED
  } 
  else { 
    digitalWrite(ledPin, LOW); // Apaga LED 
  } 
} 
