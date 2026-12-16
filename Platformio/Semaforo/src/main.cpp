/*
Autor: Bryan Dariel Rondón Saldaña 
Proyecto: Semaforo automatico 
Placa: ESP32-S2 

[QUÉ HAREMOS]
En este proyecto realizamos un semaforo automatizado mediante sensores de presencia, con lógica de rotonda. 
 Constará de 4 semaforos (S0, S1, S2, S3): LEDs verde y rojo. 
 Semaforo encendido = 1 (Verde), Semaforo apagado = 0 (Rojo). 
 Todos inician en rojo, por temas de seguridad. Si iniciamos en verde, puede haber choque si se dan ciertas circustancias.
 Se puede indicar con un LED si un semaforo esta en verde o rojo. 
 Si aparece un auto, se activa su semáforo correspondiente junto a los dos Sn anteriores pero no al siguiente. 
 Si aparecen dos autos al mismo tiempo en rutas adyacentes (S1 y S3 o S0 y S2) se activarán ambos, apagando los otros adyacentes. 
 Si aparecen dos autos al mismo tiempo en rutas seguidas (S0 y S1, prioriza S0 junto a su adyacente S2 y, Sn anterior, S3). 
 Si aparecen tres autos, priorizar los adyacentes (S1, S2 y S3; activa S1 y S3, apaga S2 y S0). 
 Si aparecen 4 autos, priorizaré S0 junto a su adyacente S2, desactivando S1 y S3. 
 En mayoria de casos, S0 tiene prioridad. 

[TABLA DE VERDAD] 
Nu | P0 | P1 | P2 | P3 || S0 | S1 | S2 |S3 | ESTADO 
0  | 0  | 0  | 0  | 0  || 0  | 0  | 0  | 0 | Inicio (todos en rojo) 
1  | 0  | 0  | 0  | 1  || 0  | 1  | 1  | 1 | S1, S2 y S3 activos 
2  | 0  | 0  | 1  | 0  || 1  | 1  | 1  | 0 | S0, S1 y S2 activos 
3  | 0  | 0  | 1  | 1  || 1  | 0  | 1  | 0 | S0 y S2 activos 
4  | 0  | 1  | 0  | 0  || 1  | 1  | 0  | 1 | S0, S1 y S3 activos 
5  | 0  | 1  | 0  | 1  || 0  | 1  | 0  | 1 | S1 y S3 activos 
6  | 0  | 1  | 1  | 0  || 0  | 1  | 0  | 1 | S1 y S3 activos 
7  | 0  | 1  | 1  | 1  || 0  | 1  | 0  | 1 | S1 y S3 activos 
8  | 1  | 0  | 0  | 0  || 1  | 0  | 1  | 1 | S0, S2 y S3 activos 
9  | 1  | 0  | 0  | 1  || 1  | 0  | 1  | 0 | S0 y S2 activos 
10 | 1  | 0  | 1  | 0  || 1  | 0  | 1  | 0 | S0 y S2 activos 
11 | 1  | 0  | 1  | 1  || 1  | 0  | 1  | 0 | S0 y S2 activos 
12 | 1  | 1  | 0  | 0  || 1  | 0  | 1  | 1 | S0, S2 y S3 activos 
13 | 1  | 1  | 0  | 1  || 1  | 0  | 1  | 0 | S0 y S2 activos 
14 | 1  | 1  | 1  | 0  || 1  | 0  | 1  | 0 | S0 y S2 activos 
15 | 1  | 1  | 1  | 1  || 1  | 0  | 1  | 0 | S0 y S2 activos 
*/

// Librerias 
#include <Arduino.h>
#include <stdio.h>
#include <string.h>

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
// Salidas 
#define LED 2 
#define S0  13 
#define S1  14 
#define S2  15 
#define S3  16 

// Entradas 
#define P0 4 
#define P1 5 
#define P2 23 
#define P3 25 

// Prototipo de funciones
void Selector ();

// Main
void setup() { 

  pinMode(LED, OUTPUT);
  pinMode(S0, OUTPUT);
  pinMode(S1, OUTPUT);
  pinMode(S2, OUTPUT);
  pinMode(S3, OUTPUT);

  pinMode(P0, INPUT);
  pinMode(P1, INPUT);
  pinMode(P2, INPUT);
  pinMode(P3, INPUT);

  digitalWrite(LED, 1);

  wait(10);
}

void loop() {

}

// Funciones
void Selector () {
  
  if (P0 == 1 && P3 == 0) {

  }

  else if  ()
}