#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>
#include "secrets.h"

// -------------------- Pines --------------------
#define LED_PIN 2 

#define PMS_RX 16 // Pin TX2 
#define PMS_TX 17 // Pin RX2 

#define BME_SDA 21 
#define BME_SCL 22 

// -------------------- Intervalos --------------------
#define INTERVALO_BME_MS 2000UL 
#define INTERVALO_MQTT_MS 5000UL 

#define INTERVALO_INTENTO_WIFI_MS 12000UL 
#define INTERVALO_REINTENTO_MQTT_MS 3000UL 
#define INTERVALO_REINTENTO_BME_MS 30000UL 

// -------------------- Antigüedad máxima --------------------
#define MAX_EDAD_PMS_MS 15000UL
#define MAX_EDAD_BME_MS 10000UL

// -------------------- MQTT --------------------
#define MQTT_BROKER "broker.hivemq.com"
#define MQTT_PORT 1883

#define ESTACION_ID "estacion01"
// El topic base se define en secrets.h (TOPIC_BASE) para que no se publique.
#define MQTT_TOPIC_BASE TOPIC_BASE

#endif