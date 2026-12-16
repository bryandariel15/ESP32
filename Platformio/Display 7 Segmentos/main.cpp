/* 
Proyecto: Display de 7 segmentos 
Placa: ESP32 

Un display de 7 segmentos es un arreglo que integra 8 LED en un solo componente, 
usando 7 de ellos para formar visualmente los números del 0 al 9 
y el LED restante como punto decimal. 

Para este caso es necesario usar un decodificador, como el HD74LS48P (Buscar DataSheet). 
Y 7+1 resistencias de 330-470 Ohms para proteger los leds, por cada display. 

- Datasheet del HD74LS47P: https://www.alldatasheet.com/datasheet-pdf/view/64063/HITACHI/HD74LS47P.html
- Datasheet del Display 7 segs: https://www.taloselectronics.com/blogs/tutoriales/display-7-segmentos

Este codigo esta hecho para Anodo común, si se trabaja con Catodo común se debe: 
  Opción 1: Comprar el HD74LS47P y sustituirlo con el HD74LS48P, o viceversa. 
  Opcion 2: Cambiar cada LOW por HIGH, y viceversa. 
  Opcion 3: Diseñar un codigo con operadores ternarios (catodo : anodo) 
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
#define pinA 13 // LSB (Less Significant Byte) - Entrada A del decodificador (Bit 0) 
#define pinB 14 // Entrada B del decodificador (Bit 1) 
#define pinC 15 // Entrada C del decodificador (Bit 2) 
#define pinD 18 // MSB (Most Significant Byte) - Entrada D del decodificador (Bit 3) 
#define pinP 4  // Punto decimal - Se conecta DIRECTAMENTE al display con resistencia de 330Ω 

#define LED 2 // LED interno del ESP32 (opcional) 

void display(int numero, int punto); // Funcion que recibe el numero y, 1 o 0 si el punto esta activado 

void setup() { 

  // Inicialización de pines 
  pinMode(pinA, OUTPUT); // 1 
  pinMode(pinB, OUTPUT); // 2 
  pinMode(pinC, OUTPUT); // 4 
  pinMode(pinD, OUTPUT); // 8 
  pinMode(pinP, OUTPUT); // Punto 

  pinMode(LED, OUTPUT); 
  digitalWrite(LED, HIGH); 
  
  Serial.begin(115200); // Comunicación serial 
}

void loop() { 

  display(0, 0); 
  display(1, 1); 
  display(2, 0); 
  display(3, 1); 
  display(4, 0); 
  display(5, 1); 
  display(6, 0); 
  display(7, 1); 
  display(8, 0); 
  display(9, 1); 
} 

void display(int numero, int punto){ 

  switch(numero) { 

    case 0: // 0000 
      digitalWrite(pinA, LOW);    // 1 
      digitalWrite(pinB, LOW);   //  2 
      digitalWrite(pinC, LOW);  //   4 
      digitalWrite(pinD, LOW); //    8 
    break;

    case 1: // 0001 
      digitalWrite(pinA, HIGH);    // 1 
      digitalWrite(pinB, LOW);    //  2 
      digitalWrite(pinC, LOW);   //   4 
      digitalWrite(pinD, LOW);  //    8 
    break;

    case 2: // 0010 
      digitalWrite(pinA, LOW);     // 1 
      digitalWrite(pinB, HIGH);   //  2 
      digitalWrite(pinC, LOW);   //   4 
      digitalWrite(pinD, LOW);  //    8 
    break; 

    case 3: // 0011 
      digitalWrite(pinA, HIGH);    // 1 
      digitalWrite(pinB, HIGH);   //  2 
      digitalWrite(pinC, LOW);   //   4 
      digitalWrite(pinD, LOW);  //    8 
    break; 

    case 4: // 0100 
      digitalWrite(pinA, LOW);     // 1 
      digitalWrite(pinB, LOW);    //  2 
      digitalWrite(pinC, HIGH);  //   4 
      digitalWrite(pinD, LOW);  //    8 
    break; 

    case 5: // 0101 
      digitalWrite(pinA, HIGH);   // 1 
      digitalWrite(pinB, LOW);   //  2 
      digitalWrite(pinC, HIGH); //   4 
      digitalWrite(pinD, LOW); //    8 
    break;

    case 6: // 0110 
      digitalWrite(pinA, LOW);    // 1 
      digitalWrite(pinB, HIGH);  //  2 
      digitalWrite(pinC, HIGH); //   4  
      digitalWrite(pinD, LOW); //    8 
    break;

    case 7: // 0111 
      digitalWrite(pinA, HIGH);   // 1 
      digitalWrite(pinB, HIGH);  //  2 
      digitalWrite(pinC, HIGH); //   4 
      digitalWrite(pinD, LOW); //    8 
    break;

    case 8: // 1000 
      digitalWrite(pinA, LOW);     // 1  
      digitalWrite(pinB, LOW);    //  2 
      digitalWrite(pinC, LOW);   //   4 
      digitalWrite(pinD, HIGH); //    8 
    break;

    case 9: // 1001 
      digitalWrite(pinA, HIGH);    // 1 
      digitalWrite(pinB, LOW);    //  2 
      digitalWrite(pinC, LOW);   //   4 
      digitalWrite(pinD, HIGH); //    8 
    break;

    default:
    break;
  }

  if (punto == 1){
    digitalWrite(pinP, HIGH); 
  }
  else {
    digitalWrite(pinP, LOW);
  }

  Serial.print("Numero: ");
  Serial.println(numero);
  
  delay(1000);
} 
