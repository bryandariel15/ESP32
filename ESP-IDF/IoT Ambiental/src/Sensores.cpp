#include "Sensores.h"
#include "Config.h"

#include <Wire.h>
#include <math.h>
#include <string.h>

void Sensores::begin() {
    
    _pmsSerial.begin(9600, SERIAL_8N1, PMS_RX, PMS_TX);
    _bytesRecibidos = 0;
    _pmsDisponible = false;

    Serial.println("PMS5003: UART2 inicializada a 9600 baudios.");

    Wire.begin(BME_SDA, BME_SCL);
    reintentarBME();
}

bool Sensores::actualizarPMS() {
    bool nuevaLectura = false;

    while (_pmsSerial.available() > 0) {
        const uint8_t dato = static_cast<uint8_t>(_pmsSerial.read());

        if (_bytesRecibidos < sizeof(_trama)) {
            _trama[_bytesRecibidos++] = dato;
        } else {
            _bytesRecibidos = 0;
        }

        // Buscar la cabecera 0x42 0x4D.
        if (_bytesRecibidos >= 1 && _trama[0] != 0x42) {
            memmove(_trama, _trama + 1, --_bytesRecibidos);
        }

        if (_bytesRecibidos >= 2 && _trama[1] != 0x4D) {
            memmove(_trama, _trama + 1, --_bytesRecibidos);
        }

        if (_bytesRecibidos == sizeof(_trama)) {
            if (procesarTramaPMS()) {
                nuevaLectura = true;
                _bytesRecibidos = 0;
            } else {
                // Desplazar un byte para volver a buscar la cabecera.
                memmove(_trama, _trama + 1, --_bytesRecibidos);
            }
        }
    }

    return nuevaLectura;
}

bool Sensores::procesarTramaPMS() {

    if (_trama[0] != 0x42 || _trama[1] != 0x4D) {
        return false;
    }

    const uint16_t longitud =
        (static_cast<uint16_t>(_trama[2]) << 8) | _trama[3];

    // Una trama estándar PMS5003 tiene 28 bytes de datos
    // después de los dos bytes de longitud.
    if (longitud != 28) {
        return false;
    }

    uint16_t suma = 0;
    for (size_t i = 0; i < 30; ++i) {
        suma += _trama[i];
    }

    const uint16_t checksum =
        (static_cast<uint16_t>(_trama[30]) << 8) | _trama[31];

    if (suma != checksum) {
        return false;
    }

    // Concentraciones en ambiente atmosférico (Data4 a Data6): bytes 10 a 15.
    // (Los bytes 4 a 9 son CF=1, pensados para entorno de fábrica.)
    _datosPMS.pm1 =
        (static_cast<uint16_t>(_trama[10]) << 8) | _trama[11];
    _datosPMS.pm25 =
        (static_cast<uint16_t>(_trama[12]) << 8) | _trama[13];
    _datosPMS.pm10 =
        (static_cast<uint16_t>(_trama[14]) << 8) | _trama[15];

    _ultimaLecturaPMS = millis();
    _pmsDisponible = true;

    return true;
}

bool Sensores::actualizarBME() {
    if (!_bmeDisponible) {
        return false;
    }

    // La biblioteca no detecta si el sensor se desconectó: devuelve datos
    // basura que parecen válidos. Se comprueba que siga respondiendo en I2C.
    Wire.beginTransmission(_direccionBME);
    if (Wire.endTransmission() != 0) {
        _bmeDisponible = false;
        Serial.println("BME280: sin respuesta en I2C. Se reintentará la detección.");
        return false;
    }

    const float temperatura = _bme.readTemperature();
    const float humedad = _bme.readHumidity();
    const float presion = _bme.readPressure() / 100.0F; // Pa -> hPa

    if (!isfinite(temperatura) ||
        !isfinite(humedad) ||
        !isfinite(presion)) {
        Serial.println("BME280: lectura no válida.");
        return false;
    }

    _datosBME.temperatura = temperatura;
    _datosBME.humedad = humedad;
    _datosBME.presion = presion;
    _ultimaLecturaBME = millis();

    return true;
}

bool Sensores::reintentarBME() {
    _bmeDisponible = false;
    _direccionBME = 0;

    if (_bme.begin(0x76, &Wire)) {
        _direccionBME = 0x76;
    } else if (_bme.begin(0x77, &Wire)) {
        _direccionBME = 0x77;
    }

    if (_direccionBME != 0) {
        _bmeDisponible = true;
        Serial.println("BME280 detectado correctamente.");
        return true;
    }

    Serial.println("BME280 no detectado en 0x76 ni 0x77.");
    return false;
}

bool Sensores::pmsDisponible() const {
    return _pmsDisponible;
}

bool Sensores::bmeDisponible() const {
    return _bmeDisponible;
}

bool Sensores::pmsReciente(unsigned long maxEdadMs) const {
    return _pmsDisponible &&
           (millis() - _ultimaLecturaPMS <= maxEdadMs);
}

bool Sensores::bmeReciente(unsigned long maxEdadMs) const {
    return _bmeDisponible &&
           (millis() - _ultimaLecturaBME <= maxEdadMs);
}

DatosPMS Sensores::obtenerPMS() const {
    return _datosPMS;
}

DatosBME Sensores::obtenerBME() const {
    return _datosBME;
}
