#include <Arduino.h>

#define LED 2

void setup() {
  // Codigo que se ejecuta una vez
  pinMode(LED, OUTPUT); // Configura el LED (Pin 2) como Salida
  Serial.begin(115200);
  Serial.println("ESP32 iniciado correctamente");
}

void loop() {
  // Codigo que se ejecuta indeterminablemente 
  Serial.println("Hola Mundo"); // Println hace autoespaciodo. Print no lo hace.
  digitalWrite(LED, HIGH); // DigitalWrite para enviar/detener señales por un pin
  delay(1000); //delay es como wait() en milisegundos
  digitalWrite(LED, LOW);
  delay(1000);
}
