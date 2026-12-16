/* 
Asunto: Pantalla LCD 
Placa: DOIT ESP32 DEVKIT V1 

Las pantallas de cristal líquido o LCD están formadas por un número definido de píxeles 
que pueden ser a color o monocromáticos. 

Un I2C La conexión I2C (Inter-Integrated Circuit) es un sistema de comunicación entre chips 
que usa solo dos cables: uno para los datos (SDA) y otro para el reloj de sincronización (SCL). 
Permite conectar múltiples sensores, pantallas y memorias a un microcontrolador (como Arduino) 
usando los mismos pines. 

Librerias necesarias: 
- LiquidCrystal by Arduino (sin I2C) 
- LiquidCrystal_I2C by Frank de Brabander (con I2C) 
*/ 

#include <Arduino.h> 
#include <Wire.h> 
#include <LiquidCrystal_I2C.h> 

////////////////////////// 
/// Variabes y Pines //// 
//////////////////////// 
/*
- Pines que no deberia usar 
  UART: 1, 3 
  Flash externo: 6-11 
  No existen fisicamente: 20, 24, 28-31 

- Pines disponibles 
  Entrada y Salida: 4, 5, 13-14, 16-19, 21-23, 25-27, 32-33 
  Solo Salida (recomendable): 2, 15 
  Solo entrada: 34-39 
  Recomendable ADC: 32-39 
  
  ◇ Ojo 
    □ Todos los pines tiene PWM 
    □ Pin 0, 2, 12 y 15 presenta problemas en arranque del ESP32. No usar de inmediato 
    □ Pin 2 incluye encendido de LED interno 
    □ Del pin 34-39 no cuentan con resistencias Pull-Up ni Pull-Down 
*/ 

#define LED 2 

LiquidCrystal_I2C lcd(0x27, 16, 2); 

void setup() { 
  
  Wire.begin(21, 22); // Usa automáticamente SDA = pin 21, SCL = pin 22
  lcd.init();       // initialize the lcd 
  lcd.backlight(); 
  
  pinMode(LED, OUTPUT);
  digitalWrite(LED, HIGH);
  
  Serial.begin(115200);
}

void loop() { 

  if (Serial.available() > 0) { // Para verificar si se tiene información pendiente de leer en el bus serial

    delay(100); // Permitir que la información termine de recibirse en el bus serial
    lcd.clear(); // Para quitar cualquier texto o imagen que se encuentre en la LCD

    while (Serial.available() > 0) { 
      lcd.write(Serial.read()); 
    } 
  } 
} 
