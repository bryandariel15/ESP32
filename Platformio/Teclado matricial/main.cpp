/* 
Proyecto: Uso del Teclado Matricial 
Placa: ESP32 

Un teclado matricial es un arreglo de botones interconectados de tal manera que es posible 
identificar qué botón se está presionando energizando alguna de sus terminales 
y verificando la respuesta en las terminales restantes. 

       C1  C2  C3  C4
       |   |   |   |
F1     1   2   3   A
F2     4   5   6   B
F3     7   8   9   C
F4     *   0   #   D

En el monitor serial deberás observar el valor de la tecla que oprimas en el teclado matricial. 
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
  Entrada y Salida: 4, 5, 13-19, 23, 25-27, 32-33 
  Solo Salida (recomendable): 2, 15 
  Solo entrada: 34-39 
  Recomendable ADC: 32-39 

  ◇ Ojo 
    □ Todos los pines tiene PWM 
    □ Pin 0, 2, 12 y 15 presenta problemas en arranque del ESP32. No usar de inmediato 
    □ Pin 2 incluye encendido de LED interno 
    □ Del pin 34-39 no cuentan con resistencias Pull-Up ni Pull-Down 
*/ 
// Definición de pines
#define LED   2
#define pinF1 13
#define pinF2 14
#define pinF3 15
#define pinF4 18

#define pinC1 25
#define pinC2 26
#define pinC3 32
#define pinC4 33

// Matriz de teclas
const char keys[4][4] = {
  {'1','2','3','A'},
  {'4','5','6','B'},
  {'7','8','9','C'},
  {'*','0','#','D'}
};

// Pines de filas y columnas
const int rowPins[4] = {pinF1, pinF2, pinF3, pinF4};
const int colPins[4] = {pinC1, pinC2, pinC3, pinC4};

char lastKey = 0;
bool keyPressed = false;
unsigned long lastDebounceTime = 0;
const unsigned long debounceDelay = 50;

void setup() {
  // Configurar filas como salidas
  for (int i = 0; i < 4; i++) {
    pinMode(rowPins[i], OUTPUT);
    digitalWrite(rowPins[i], HIGH);
  }
  
  // Configurar columnas como entradas con pull-up
  for (int i = 0; i < 4; i++) {
    pinMode(colPins[i], INPUT_PULLUP);
  }
  
  pinMode(LED, OUTPUT);
  digitalWrite(LED, HIGH);
  
  Serial.begin(115200);
  Serial.println("Teclado matricial iniciado");
}

char readKeypad() {
  for (int row = 0; row < 4; row++) {
    // Activar fila actual (LOW para detectar pulsación)
    digitalWrite(rowPins[row], LOW);
    
    // Leer todas las columnas
    for (int col = 0; col < 4; col++) {
      if (digitalRead(colPins[col]) == LOW) {
        // Esperar un momento para debounce
        delay(10);
        
        // Verificar nuevamente (confirmar pulsación)
        if (digitalRead(colPins[col]) == LOW) {
          // Desactivar fila antes de retornar
          digitalWrite(rowPins[row], HIGH);
          return keys[row][col];
        }
      }
    }
    
    // Desactivar fila
    digitalWrite(rowPins[row], HIGH);
  }
  
  return 0; // Ninguna tecla presionada
}

void loop() {
  char currentKey = readKeypad();
  
  // Detectar nueva pulsación (solo cuando se presiona y no estaba presionada antes)
  if (currentKey != 0 && !keyPressed) {
    // Verificar debounce con tiempo
    if (millis() - lastDebounceTime > debounceDelay) {
      Serial.println(currentKey);
      keyPressed = true;
      lastKey = currentKey;
      lastDebounceTime = millis();
      
      // Parpadeo LED para feedback visual
      digitalWrite(LED, LOW);
      delay(100);
      digitalWrite(LED, HIGH);
    }
  }
  
  // Resetear estado cuando se suelta la tecla
  if (currentKey == 0 && keyPressed) {
    keyPressed = false;
    lastDebounceTime = millis();
  }
  
  // Pequeño delay para evitar sobrecarga
  delay(10);
}
