/* 
Proyecto: Display de 7 segmentos 
Placa: ESP32 

Un display de 7 segmentos es un arreglo que integra 8 LED en un solo componente, 
usando 7 de ellos para formar visualmente los números del 0 al 9 
y el LED restante como punto decimal. 

- Datasheet del Display 7 segs: https://www.taloselectronics.com/blogs/tutoriales/display-7-segmentos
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
// Pines directos a cada segmento del display
#define pinA 13
#define pinB 14
#define pinC 15
#define pinD 16
#define pinE 17
#define pinF 18
#define pinG 19
#define pinP 4   // Punto decimal

#define LED 2
// Tu display 5161BS es ANODO COMUN, así que esto va en false
#define CATODO_COMUN false

int nivel(int valorLogico) {
  return CATODO_COMUN ? valorLogico : !valorLogico;
  // Cátodo común: enciende con HIGH, se respeta el valor
  // Ánodo común: enciende con LOW, se invierte el valor
}

// Tabla de segmentos por dígito (a,b,c,d,e,f,g) en lógica de cátodo común
// 1 = segmento encendido, 0 = segmento apagado
bool tabla[10][7] = {
  {1,1,1,1,1,1,0}, // 0
  {0,1,1,0,0,0,0}, // 1
  {1,1,0,1,1,0,1}, // 2
  {1,1,1,1,0,0,1}, // 3
  {0,1,1,0,0,1,1}, // 4
  {1,0,1,1,0,1,1}, // 5
  {1,0,1,1,1,1,1}, // 6
  {1,1,1,0,0,0,0}, // 7
  {1,1,1,1,1,1,1}, // 8
  {1,1,1,1,0,1,1}  // 9
};

void display(int numero, int punto);

void setup() {
  pinMode(pinA, OUTPUT);
  pinMode(pinB, OUTPUT);
  pinMode(pinC, OUTPUT);
  pinMode(pinD, OUTPUT);
  pinMode(pinE, OUTPUT);
  pinMode(pinF, OUTPUT);
  pinMode(pinG, OUTPUT);
  pinMode(pinP, OUTPUT);

  pinMode(LED, OUTPUT);
  digitalWrite(LED, HIGH);

  Serial.begin(115200);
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

void display(int numero, int punto) {
  if (numero < 0 || numero > 9) return;

  digitalWrite(pinA, nivel(tabla[numero][0]));
  digitalWrite(pinB, nivel(tabla[numero][1]));
  digitalWrite(pinC, nivel(tabla[numero][2]));
  digitalWrite(pinD, nivel(tabla[numero][3]));
  digitalWrite(pinE, nivel(tabla[numero][4]));
  digitalWrite(pinF, nivel(tabla[numero][5]));
  digitalWrite(pinG, nivel(tabla[numero][6]));
  digitalWrite(pinP, nivel(punto));

  Serial.print("Numero: ");
  Serial.println(numero);

  delay(1000);
}
