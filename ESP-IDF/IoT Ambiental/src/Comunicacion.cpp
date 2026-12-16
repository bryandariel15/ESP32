#include "Comunicacion.h" 
#include "Config.h" 
#include "secrets.h" 

#include <math.h> 
#include <stdio.h> 

void Comunicacion::begin() {

    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(false);
    WiFi.persistent(false);

    _mqtt.setServer(MQTT_BROKER, MQTT_PORT);
    _mqtt.setKeepAlive(30);
    _mqtt.setSocketTimeout(2);
    _mqtt.setBufferSize(512);

    intentarSiguienteRed();
}

void Comunicacion::actualizar() {
    if (WiFi.status() != WL_CONNECTED) {
        if (!_intentoWiFiIniciado ||
            millis() - _ultimoIntentoWiFi >= INTERVALO_INTENTO_WIFI_MS) {
            intentarSiguienteRed();
        }
        return;
    }

    if (!_mqtt.connected()) {
        if (millis() - _ultimoIntentoMQTT >= INTERVALO_REINTENTO_MQTT_MS) {
            conectarMQTT();
        }
        return;
    }

    _mqtt.loop();
}

void Comunicacion::intentarSiguienteRed() {
    
    if (NUM_REDES_WIFI == 0) {
        Serial.println("Wi-Fi: no hay redes configuradas.");
        return;
    }

    WiFi.disconnect(false, false);

    const RedWiFi& red = REDES_WIFI[_indiceRed];

    Serial.print("Wi-Fi: intentando conectar a ");
    Serial.println(red.ssid);

    WiFi.begin(red.ssid, red.clave);

    _ultimoIntentoWiFi = millis();
    _intentoWiFiIniciado = true;

    _indiceRed = (_indiceRed + 1) % NUM_REDES_WIFI;
}

void Comunicacion::conectarMQTT() {
    
    _ultimoIntentoMQTT = millis();

    char clientId[40];
    snprintf(
        clientId,
        sizeof(clientId),
        "ESP32-Ambiental-%08lX",
        static_cast<unsigned long>(ESP.getEfuseMac() & 0xFFFFFFFFULL)
    );

    char topicEstado[120];
    crearTopic(topicEstado, sizeof(topicEstado), "estado");

    Serial.println("MQTT: intentando conectar al broker...");

    // Last Will: si se pierde inesperadamente la conexión,
    // el broker publica "offline" en el topic de estado.
    const bool conectado = _mqtt.connect(
        clientId,
        topicEstado,
        1,
        true,
        "offline"
    );

    if (conectado) {
        Serial.println("MQTT: conectado.");
        publicarTexto(topicEstado, "online");
    } else {
        Serial.print("MQTT: error de conexión, estado ");
        Serial.println(_mqtt.state());
    }
}

void Comunicacion::crearTopic(

    char* destino,
    size_t capacidad,
    const char* sufijo
) {
    snprintf(destino, capacidad, "%s%s", MQTT_TOPIC_BASE, sufijo);
}

bool Comunicacion::publicarTexto(
    
    const char* topic,
    const char* valor
) {
    if (!_mqtt.connected()) {
        return false;
    }

    // Retain permite que el panel reciba el último valor publicado.
    return _mqtt.publish(topic, valor, true);
}

bool Comunicacion::publicarNumero(
    const char* topic,
    float valor,
    uint8_t decimales
) {
    if (!isfinite(valor)) {
        return false;
    }

    char payload[24];
    snprintf(payload, sizeof(payload), "%.*f", decimales, valor);

    return publicarTexto(topic, payload);
}

bool Comunicacion::publicarMediciones(
    const DatosPMS& pms,
    bool pmsValido,
    const DatosBME& bme,
    bool bmeValido
) {
    if (!_mqtt.connected()) {
        return false;
    }

    char topic[128];
    bool resultado = true;

    crearTopic(topic, sizeof(topic), "pms5003/estado");
    resultado &= publicarTexto(topic, pmsValido ? "online" : "offline");

    if (pmsValido) {
        crearTopic(topic, sizeof(topic), "pms5003/pm1");
        resultado &= publicarNumero(topic, pms.pm1, 0);

        crearTopic(topic, sizeof(topic), "pms5003/pm25");
        resultado &= publicarNumero(topic, pms.pm25, 0);

        crearTopic(topic, sizeof(topic), "pms5003/pm10");
        resultado &= publicarNumero(topic, pms.pm10, 0);
    } 

    crearTopic(topic, sizeof(topic), "bme280/estado");
    resultado &= publicarTexto(topic, bmeValido ? "online" : "offline");

    if (bmeValido) {
        crearTopic(topic, sizeof(topic), "bme280/temperatura");
        resultado &= publicarNumero(topic, bme.temperatura, 2);

        crearTopic(topic, sizeof(topic), "bme280/humedad");
        resultado &= publicarNumero(topic, bme.humedad, 2);

        crearTopic(topic, sizeof(topic), "bme280/presion");
        resultado &= publicarNumero(topic, bme.presion, 2);
    }

    return resultado;
}

bool Comunicacion::wifiConectado() const {
    return WiFi.status() == WL_CONNECTED;
}

bool Comunicacion::mqttConectado() {
    return _mqtt.connected();
}