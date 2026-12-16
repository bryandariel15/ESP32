/* 
Proyecto: IoT Ambiental 
Placa: ESP32 

[CONCEPTOS] 
- UART: comunicación serial; el sensor envía tramas de 32 bytes a 9600 baudios. 
- Checksum: suma de los primeros 30 bytes que confirma que la trama no llegó corrupta. 
- MQTT: modelo publicador/suscriptor. El ESP32 publica en "topics" y el celular se suscribe. 
- Loop no bloqueante: millis() en lugar de delay() para no frenar la lectura ni el MQTT. 

[QUÉ HAREMOS] 
- El PMS5003 mide partículas PM1.0, PM2.5 y PM10. 
- El BME280 mide temperatura, humedad y presión atmosférica. 
- El ESP32 recibe las mediciones mediante UART e I2C. 
- El ESP32 procesa los datos y se conecta a Internet por Wi-Fi. 
- Publica los datos mediante MQTT. 
- Un servidor recibe los datos y los almacena. 
- Un dashboard web muestra mediciones, gráficas, históricos y alertas. 

[COMPONENTES] 
- ESP32 3.3V 
- Regulador de voltaje 5V (LM7805) 
- Protoboard 
- Cables jumpers 
- Modulo PMS5003 (5V)
- Modulo BME280 (3.3V)
- Pantalla OLED SSD1306 
- Sensor SCD40/SCD41 

[BIBLIOTECA] 
- knolleary/PubSubClient@^2.8 
- adafruit/Adafruit BME280 Library 
- Adafruit/Adafruit Unified Sensor 
*/ 

#include <Arduino.h>  
#include <stdio.h> 
#include <stdint.h> 
#include <string.h> 

#include <WiFi.h> 
#include <Wire.h> 
#include <PubSubClient.h> 

#include <Adafruit_Sensor.h> 
#include <Adafruit_BME280.h> 

#include "Sensores.h" 
#include "Comunicacion.h" 
#include "Config.h" 
#include "secrets.h" // REDES[], NUM_REDES y TOPIC_BASE 

/* ---------- PINES ---------- 
- Pines que no deberia usar 
  UART: 1, 3 
  Flash externo: 6-11 
  No existen fisicamente: 20, 24, 28-31 

- Pines disponibles
  Entrada y Salida: 2, 4, 5, 13-19, 21-23, 25-27, 32-33.
  Solo Salida (recomendable): 2, 15 
  Solo entrada: 34-39.
  Recomendable ADC: 32-39.

  ◇ Ojo
    □ Todos los pines tiene PWM, excepto los pines 34-39 que son de entrada.
    □ Pin 0, 2, 5, 12 y 15 presenta problemas en arranque del ESP32. No usar de inmediato. 
    □ Pin 2 incluye encendido de LED interno. 
    □ Del pin 34-39 no cuentan con resistencias Pull-Up ni Pull-Down. 
*/

Sensores sensores; 
Comunicacion comunicacion; 

unsigned long ultimaLecturaBME = 0;
unsigned long ultimaPublicacionMQTT = 0;
unsigned long ultimoReintentoBME = 0;

void setup() {
    
    Serial.begin(115200);
    pinMode(LED_PIN, OUTPUT);
    digitalWrite(LED_PIN, LOW);
    
    Serial.println();
    Serial.println("================================");
    Serial.println(" SISTEMA IoT DE CALIDAD DEL AIRE");
    Serial.println(" ESP32 DevKit V1");
    Serial.println("================================");

    sensores.begin();
    comunicacion.begin();

    const unsigned long ahora = millis();
    ultimaLecturaBME = ahora;
    ultimoReintentoBME = ahora;
    ultimaPublicacionMQTT = ahora;
} 

void loop() { 

    const unsigned long ahora = millis();

    // Leer continuamente el PMS5003, sin imprimir cada trama 
    sensores.actualizarPMS();

    // Gestionar Wi-Fi y MQTT 
    comunicacion.actualizar();

    // Reintentar el BME280 si no fue detectado 
    if (!sensores.bmeDisponible() &&
        ahora - ultimoReintentoBME >= INTERVALO_REINTENTO_BME_MS) {

        ultimoReintentoBME = ahora;
        sensores.reintentarBME();
    }
    
    // Actualizar el BME280 cada 2 segundos 
    if (ahora - ultimaLecturaBME >= INTERVALO_BME_MS) {

        ultimaLecturaBME = ahora;
        sensores.actualizarBME();
    }

    // Publicar e imprimir cada 5 segundos 
    if (ahora - ultimaPublicacionMQTT >= INTERVALO_MQTT_MS) {

        ultimaPublicacionMQTT = ahora;

        const bool pmsValido =
            sensores.pmsReciente(MAX_EDAD_PMS_MS);

        const bool bmeValido =
            sensores.bmeReciente(MAX_EDAD_BME_MS);

        const DatosPMS pms = sensores.obtenerPMS();
        const DatosBME bme = sensores.obtenerBME();

        // Publicar por MQTT 
        if (comunicacion.mqttConectado()) {

            const bool publicado = comunicacion.publicarMediciones(
                pms, pmsValido, bme, bmeValido
            );

            Serial.println(
                publicado
                    ? "MQTT: publicación completada."
                    : "MQTT: una o más publicaciones fallaron."
            );
        }

        // Mostrar el estado de las conexiones y sensores 
        Serial.printf(
            "Estado | Wi-Fi: %s | MQTT: %s | PMS: %s | BME: %s\n",
            comunicacion.wifiConectado() ? "online" : "offline",
            comunicacion.mqttConectado() ? "online" : "offline",
            pmsValido ? "online" : "offline",
            bmeValido ? "online" : "offline"
        );

        // Mostrar una sola lectura del PMS5003 
        if (pmsValido) {

            Serial.printf(
                "PMS5003 | PM1.0: %u ug/m3 | PM2.5: %u ug/m3 | PM10: %u ug/m3\n",
                static_cast<unsigned int>(pms.pm1),
                static_cast<unsigned int>(pms.pm25),
                static_cast<unsigned int>(pms.pm10)
            );

        } else {
            Serial.println("PMS5003 | Sin datos disponibles.");
        }

        // Mostrar una sola lectura del BME280 
        if (bmeValido) {

            Serial.printf(
                "BME280 | T: %.2f C | H: %.2f %% | P: %.2f hPa\n",
                bme.temperatura, 
                bme.humedad, 
                bme.presion 
            ); 

        } else { 
            Serial.println("BME280 | Sin datos disponibles."); 
        } 

        Serial.println("--------------------------------"); 
    } 

    // LED encendido cuando MQTT está conectado 
    digitalWrite( 
        LED_PIN, 
        comunicacion.mqttConectado() ? HIGH : LOW 
    );

    yield(); 
} 