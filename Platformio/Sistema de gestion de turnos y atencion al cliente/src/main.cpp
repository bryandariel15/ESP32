/* 
Autor: Bryan Dariel Rondon Saldaña
Proyecto: Sistema de gestión de turnos y atención al cliente
Placa: ESP32  

[QUÉ HAREMOS] 
En este proyecto, diseñaremos un gestor de turnos y atención al cliente. 
 Un botón pulsador para que el ciente tome su turno, en un display debe aumentar el número.
 Un botón del lado del operario para llamar al siguiente cliente. El número no puede ser mayor que el display del cliente.
 Dos displays para el cliente, dos para el operario. 
 Una base que almacene la racha máxima alcanzada de clientes, mostrada en otro display. 
Una base que almacene el promedio de clientes. 

[PREGUNTAS]
¿Y si el operario esta en el celular y no ve que llegó un cliente? ¿Y si lo esta el cliente y no ve que es su turno?

[COMPONENTES] 
- ESP32 
*/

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

#define LED    2
#define BtnClt 4
#define BtnOp  5


void setup() {
  
}

void loop() {
  
}