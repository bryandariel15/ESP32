#include <Arduino.h>

/*
Proyecto: 
Placa: ESP32

Se necesita un programa que: 

1. Controle el encendido y apagado de un motor DC por medio de un botón pulsador, 
  de modo que al presionar el botón una vez se encienda y al presionarlo nuevamente, se apague. 

2. Cambiar el sentido de giro del mismo motor con otro botón pulsador, es decir, 
  el motor deberá girar al sentido contrario cada vez que se presione el botón. 

3. Controlar la velocidad del mismo motor con un potenciómetro, de modo que,
 al girar el potenciómetro en un sentido, el motor incrementará su velocidad 
 hasta llegar a su velocidad máxima en el punto máximo del potenciómetro y 
 disminuirá hasta detenerse en el punto mínimo del potenciómetro. 

4. Mostrar en el monitor serial el voltaje que se le está suministrando al motor 
  con base en la posición del potenciómetro. 

¿Cómo lo logramos? 
  ¿Qué necesito? 
    Componentes: 
      - Microcontroador (ESP32 en este caso)
      - Fuente de voltaje/alimentación.
        ♦ Del voltaje necesario para el MotorDC. 
      - Protoboard / Placa base.
      - Dos push-boton. 
      - Un potenciometro. 
      - Un motor DC. 
      - Modulo de PuenteH (L9110S o L298N). 
        ♦ L9110S es para motores pequeños (2.5 a 12V, 800mA). 
        ♦ L298N es para motores grandes (48V, 2A). 
          • ¡Ojo, no se puede conectar un motor directamente al ESP32 sin modulo, en este caso.
            En otras aplicaciones se usa Relé o MOSFET con diodo conectado inversamente. 
    
    Pines que usaremos: 
      - Boton de encendido. 
        ♦ Sera un pin configurado como Input_PullDown para que inicie apagado.
      - Boton de giro. 
        ♦ Sera un pin configurado como Input_PullDown para que inicie apagado.
      - Potenciometro. 
        ♦ Sera un pin que usará con el metodo AnalogRead().
      - 3 pines conectados al modulo Puente H (IN1, IN2, ENA).

    Funciones que implementaremos: 
      - cambiarEstado: Encendido y apagado del motor.
      - cambiarGiro: Para cambiar el sentido del motor.
      - motorVelocidad: La velocidad del motor.

  Desarrollo:
    cambiarEstado:
      - Esta funcion tiene como proposito controlar el estado del motor: 
        Encendido/Apagado a traves de un boton.
      - El motor inicializa apagado.
      - El motor permanece en estado apagado/encendido hasta que se pulse el boton.
        ♦ Usaremos una variable entera o bool que guarde el ultimo estado del boton.
          • Cero o False apagado, True o 1 encendido.
        ♦ Segun el ultimo valor de la variable, cambia si se presiona el boton.

    cambiarGiro: 
      - Esta funcion tiene como proposito controlar la direccion de giro del motor: 
        Izquierda/Derecha a traves de un boton.
      - Usaremos una variable entera o bool que guarde el ultimo estado del boton.
          • Cero o False apagado, True o 1 encendido.
        ♦ Segun el ultimo valor de la variable, cambia si se presiona el boton.
        
    Conclusion: 
      - 
*/

//////////////////////
// Pines del ESP32 // 
///////////////////// 
/*  
- Pines que no deberia usar 
  UART: 1, 3 
  Flash externo: 6-11 

  No existen fisicamente: 20, 24, 28, 29, 30, 31 

- Pines de funcion unica 
    Solo entrada: 34-39 
    Salida (recomendable): 2, 15 

- Ojo 
    Pin 0, 2, 12 y 15 presenta problemas en arranque del ESP32. No usar de inmediato. 
    Pin 2 incluye encendido de LED interno. 
    Del pin 34-39 no cuentan con resistencias Pull-Up ni Pull-Down 
*/ 

#define pinEncendido 4 
#define pinCambio 5 

#define pinIN1 13 // Entrada1 al modulo PuenteH
#define PinIN2 14 // Entrada1 al modulo PuenteH
#define PinENA 34 // Pin del PWM 

#define Potenciometro 13 

//////////////////////////// 
// Variables y funciones // 
////////////////////////// 

// Variables globales 
int botonEstado = 0; // 1 o 0 encendido y apagado
int motorEstado = 0;
int botonGiro = 0; // 1 o 0 izquierda o derecha
int valorPot = 0; // Valor del potenciometro

// Funciones prototipo 
void cambiarEstado (); 
void cambiarGiro(); 
void velocidadMotor();  

void setup() { 
  // Codigo que se ejecuta una vez 
  pinMode(pinIN1, OUTPUT); 
  pinMode(PinIN2, OUTPUT); 
  analogWrite(PinENA, LOW); // El 0 para asegurar que este apagado

  pinMode(pinEncendido, INPUT_PULLDOWN); 
  pinMode(pinCambio, INPUT_PULLDOWN); 
  Serial.begin(9600);
  analogReadResolution(8); // Mejora la presicion de lectura analogica 
}

void loop() { 
  // Codigo que se ejecuta indeterminablemente 
  cambiarEstado();
  cambiarGiro();
} 

void cambiarEstado () { 

  // Control del encendido/apagado y velocidad del motor
  static int cambioEstado = 0; // Guarda el estado del motor 
  botonEstado = digitalRead(pinEncendido); // Lee si se presiona el boton de encender 
  
  if (botonEstado == LOW) { // Una vez presionado el boton 
    cambioEstado = 1; // Indica que ha cambiado el estado
    Serial.println("Motor encendido");
  } 
  else {
    Serial.println("Motor Apagado");
    cambioEstado = 0; 
  }
  cambioEstado = 0;
} 

void cambiarGiro() {
  
  static int cambioDireccion = 0; // Guarda si se cambio la direccion del motor

  botonGiro = digitalRead(pinCambio); 

  if (botonGiro == 1){ // Si se presiona
    cambioDireccion = 1; // Indica que ha cambiado el estado

  } 
  
  else {
    cambioDireccion = 0; 
  }

  cambioDireccion = 0; 
}
