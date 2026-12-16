#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>

#include "Sensores.h"

class Comunicacion {
public:
    void begin();
    void actualizar();

    bool wifiConectado() const;
    bool mqttConectado();

    // Publica los seis valores y los estados de sensores.
    bool publicarMediciones(
        const DatosPMS& pms,
        bool pmsValido,
        const DatosBME& bme,
        bool bmeValido
    );

private:
    WiFiClient _wifiClient;
    PubSubClient _mqtt{_wifiClient};

    size_t _indiceRed = 0;
    bool _intentoWiFiIniciado = false;

    unsigned long _ultimoIntentoWiFi = 0;
    unsigned long _ultimoIntentoMQTT = 0;

    void intentarSiguienteRed();
    void conectarMQTT();

    bool publicarTexto(const char* topic, const char* valor);
    bool publicarNumero(const char* topic, float valor, uint8_t decimales);
    void crearTopic(char* destino, size_t capacidad, const char* sufijo);
};