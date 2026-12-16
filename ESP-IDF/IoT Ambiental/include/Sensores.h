#pragma once

#include <Arduino.h>
#include <Adafruit_BME280.h>

// Concentraciones reportadas por el PMS5003, en µg/m³.
struct DatosPMS {
    uint16_t pm1 = 0;
    uint16_t pm25 = 0;
    uint16_t pm10 = 0;
};

// El BME280 entrega temperatura en °C, humedad en %
// y presión en hPa.
struct DatosBME {
    float temperatura = NAN;
    float humedad = NAN;
    float presion = NAN;
};

class Sensores {
public:
    void begin();

    // Debe llamarse frecuentemente desde loop().
    // Devuelve true cuando recibe una nueva trama PMS válida.
    bool actualizarPMS();

    // Actualiza las variables del BME280.
    bool actualizarBME();

    // Permite reintentar la detección del BME280.
    bool reintentarBME();

    bool pmsDisponible() const;
    bool bmeDisponible() const;

    bool pmsReciente(unsigned long maxEdadMs) const;
    bool bmeReciente(unsigned long maxEdadMs) const;

    DatosPMS obtenerPMS() const;
    DatosBME obtenerBME() const;

private:
    HardwareSerial _pmsSerial{2};
    Adafruit_BME280 _bme;

    DatosPMS _datosPMS;
    DatosBME _datosBME;

    uint8_t _trama[32]{};
    size_t _bytesRecibidos = 0;

    bool _pmsDisponible = false;
    bool _bmeDisponible = false;

    // Dirección I2C en la que se detectó el BME280 (0x76 o 0x77).
    uint8_t _direccionBME = 0;

    unsigned long _ultimaLecturaPMS = 0;
    unsigned long _ultimaLecturaBME = 0;

    bool procesarTramaPMS();
};