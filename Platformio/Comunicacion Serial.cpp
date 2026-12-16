/*
Asunto: Comunicacion Serial
Placa: ESP32

La comunicaicon serial sirve para comunicarse con un ordenador usando el puerto USB, 
o para comunicarse con otro microcontrolador o dispositivo a través
de los pines etiquetados como RX y TX
*/

#include <Arduino.h>

//////////////////
/// Variabes ////
////////////////

char InputData[16];

void setup() {
  // put your setup code here, to run once:
  Serial.begin(9600); // Ambos componentes deben tener la misma velocidad de baudios (bits/s)
}

void loop() {
  // put your main code here, to run repeatedly:
  if (Serial.available() > 0){
    delay(100);
    int i = 0;
    while (Serial.available() > 0){
      InputData[i] = Serial.read();
      i++;
    }
    Serial.println(InputData);
    for (int j = 0; j < 16; j++){
      InputData[j] = 0;
    }
  }
}
