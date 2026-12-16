# Sistema IoT de Monitoreo de Calidad del Aire

## Descripción

Proyecto de una estación IoT ambiental basada en ESP32 DevKit V1
(ESP32-WROOM-32), con sensores PMS5003 y BME280. El firmware está
escrito en C++ para Arduino-ESP32 y se desarrolla en Visual Studio Code
mediante PlatformIO. Las mediciones se transmiten por Wi-Fi mediante
MQTT y se visualizan en IoT MQTT Panel para Android.

## Objetivo general

Desarrollar un sistema IoT capaz de medir, transmitir y visualizar
partículas suspendidas y variables ambientales en tiempo casi real.

## Objetivos específicos

-   Medir PM1.0, PM2.5 y PM10 con el PMS5003.
-   Medir temperatura, humedad relativa y presión atmosférica con el
    BME280.
-   Validar las tramas UART del PMS5003 mediante longitud y checksum.
-   Conectar el ESP32 a redes Wi-Fi de 2.4 GHz.
-   Publicar mediciones y estados mediante MQTT.
-   Visualizar los datos en IoT MQTT Panel.
-   Detectar lecturas antiguas y pérdida de comunicación.
-   Mantener el firmware modular para facilitar su mantenimiento y
    ampliación.

## Hardware

  Componente                         Función
  ---------------------------------- ---------------------------------
  ESP32 DevKit V1 (ESP32-WROOM-32)   Control y conectividad Wi-Fi
  PMS5003                            Medición de PM1.0, PM2.5 y PM10
  BME280                             Temperatura, humedad y presión
  Fuente regulada de 5 V             Alimentación del PMS5003
  Protoboard y jumpers               Interconexión
  Teléfono Android                   IoT MQTT Panel

La pantalla OLED SSD1306 queda para una ampliación futura. Esta versión
no incorpora medición de CO₂ ni sensor SCD40/SCD41.

## Arquitectura

``` text
PMS5003 -- UART --+
                 |
BME280 --- I2C --+--> ESP32 --> Wi-Fi --> Broker MQTT
                                      |
                                      v
                               IoT MQTT Panel
                                  Android
```

El broker configurado para esta etapa es `broker.hivemq.com`, puerto
`1883`. Es un broker público sin cifrado y debe utilizarse solamente
para pruebas y demostraciones, no para información privada ni
producción.

## Estructura del proyecto

``` text
SistemaIoTAmbiental/
├── platformio.ini
├── include/
│   ├── Config.h
│   ├── secrets.h
│   ├── Sensores.h
│   └── Comunicacion.h
└── src/
    ├── main.cpp
    ├── Sensores.cpp
    └── Comunicacion.cpp
```

### Responsabilidad de los archivos

  Archivo              Responsabilidad
  -------------------- ---------------------------------------------------
  `main.cpp`           Inicialización y coordinación del ciclo principal
  `Sensores.h`         Declaración de estructuras e interfaz de sensores
  `Sensores.cpp`       Lectura PMS5003 y BME280
  `Comunicacion.h`     Declaración de la interfaz Wi-Fi/MQTT
  `Comunicacion.cpp`   Conexión Wi-Fi, reconexión MQTT y publicación
  `Config.h`           Pines, intervalos, broker y topics
  `secrets.h`          Credenciales Wi-Fi
  `platformio.ini`     Placa, framework y bibliotecas

## Conexiones

### PMS5003

  PMS5003   ESP32 DevKit V1
  --------- -----------------
  TX        GPIO 16 (RX2)
  RX        GPIO 17 (TX2)
  VCC       5 V regulados
  GND       GND

### BME280

  BME280   ESP32 DevKit V1
  -------- ----------------------------------------------
  SDA      GPIO 21
  SCL      GPIO 22
  VCC      3.3 V, si el módulo admite esta alimentación
  GND      GND

**Precauciones eléctricas y de instalación:**

-   Conectar las tierras de los módulos en común.
-   No aplicar señales de 5 V directamente a los GPIO del ESP32.
-   Verificar que la UART del PMS5003 sea compatible con lógica de 3.3
    V.
-   Verificar las especificaciones de alimentación del módulo BME280.
-   La fuente de 5 V debe soportar la corriente necesaria.
-   El LM7805 puede calentarse según la tensión de entrada y la carga;
    comprobar su disipación.
-   El PMS5003 necesita circulación de aire. Protegerlo de lluvia sin
    bloquear su entrada y salida.

## Configuración Wi-Fi

Editar `include/secrets.h` y reemplazar los ejemplos por las redes de
2.4 GHz disponibles:

``` cpp
static const RedWiFi REDES_WIFI[] = {
    {"NOMBRE_RED_2_4_GHZ", "CLAVE"},
    {"OTRA_RED_2_4_GHZ", "OTRA_CLAVE"}
};
```

El ESP32-WROOM-32 no se conecta a redes exclusivamente de 5 GHz. No
compartir `secrets.h` ni subirlo a repositorios públicos. Las
contraseñas deben mantenerse fuera de la documentación.

## Configuración MQTT

-   Broker: `broker.hivemq.com`
-   Puerto: `1883`
-   TLS: desactivado en esta configuración de pruebas
-   Usuario y contraseña: no configurados

La base de topics está definida en `include/Config.h`. Si se modifica,
actualizar también las suscripciones de IoT MQTT Panel. Se recomienda
utilizar un identificador de topics único para evitar colisiones en el
broker público.

## Topics MQTT

  Variable/estado   Topic
  ----------------- ---------------------------------------------------
  Estado general    `iot/ambiental2026/estado`
  Estado PMS5003    `iot/ambiental2026/pms5003/estado`
  PM1.0             `iot/ambiental2026/pms5003/pm1`
  PM2.5             `iot/ambiental2026/pms5003/pm25`
  PM10              `iot/ambiental2026/pms5003/pm10`
  Estado BME280     `iot/ambiental2026/bme280/estado`
  Temperatura       `iot/ambiental2026/bme280/temperatura`
  Humedad           `iot/ambiental2026/bme280/humedad`
  Presión           `iot/ambiental2026/bme280/presion`

Los valores de medición se publican como números en texto decimal. Los
estados utilizan `online` y `offline`. Las publicaciones retenidas
permiten recibir el último valor al conectarse, pero un valor retenido
no garantiza que la medición sea reciente; por eso también se publican
los estados de los sensores.

## Funciones del firmware

### PMS5003

-   UART2 a 9600 baudios.
-   Búsqueda de cabecera `0x42 0x4D`.
-   Validación de longitud de trama.
-   Validación del checksum.
-   Extracción de PM1.0, PM2.5 y PM10.
-   Control de antigüedad de la última lectura válida.

### BME280

-   Comunicación I²C por GPIO 21 y GPIO 22.
-   Detección de dirección `0x76` o `0x77`.
-   Lectura de temperatura, humedad y presión.
-   Conversión de presión de Pa a hPa.
-   Validación de valores numéricos.
-   Reintento de inicialización si no se detecta al arrancar.

### Wi-Fi y MQTT

-   Modo estación Wi-Fi.
-   Rotación entre las redes configuradas cuando no conecta.
-   Reconexión MQTT periódica.
-   Publicación individual de seis mediciones.
-   Publicación de estados de sensores y estación.
-   Last Will MQTT para anunciar `offline` ante una desconexión
    inesperada.
-   LED integrado en GPIO 2 como indicador de conexión MQTT.

El ciclo principal utiliza `millis()` para programar tareas sin esperas
largas con `delay()`. Las operaciones de conexión de las bibliotecas
Wi-Fi y MQTT pueden bloquear brevemente.

## Intervalos configurados

  Operación                              Intervalo
  ------------------------------------ -----------
  Lectura BME280                               2 s
  Publicación MQTT                             5 s
  Intento/cambio de red Wi-Fi                 12 s
  Reintento MQTT                               3 s
  Reintento de inicialización BME280          30 s
  Antigüedad máxima PMS5003                   15 s
  Antigüedad máxima BME280                    10 s

## Instalación y compilación

1.  Instalar Visual Studio Code y la extensión PlatformIO IDE.
2.  Descomprimir el proyecto y abrir su carpeta en VS Code.
3.  Configurar las redes en `include/secrets.h`.
4.  Conectar el ESP32 por USB.
5.  Ejecutar **PlatformIO: Build**.
6.  Si la compilación termina correctamente, ejecutar **PlatformIO:
    Upload**.
7.  Abrir **PlatformIO: Monitor** a 115200 baudios.

Las dependencias están declaradas en `platformio.ini`; PlatformIO las
descargará durante la primera compilación.

## Configuración de IoT MQTT Panel

Crear una conexión MQTT con el broker y puerto indicados. Añadir widgets
numéricos suscritos a los seis topics de medición y widgets de texto
para los estados. El teléfono y el ESP32 no necesitan estar en la misma
red local, pero ambos deben tener acceso al mismo broker MQTT.

## Pruebas recomendadas

1.  Comprobar que PlatformIO compila el firmware.
2.  Verificar la inicialización y recepción de datos del PMS5003 en el
    monitor serial.
3.  Comprobar que el BME280 se detecta en `0x76` o `0x77`.
4.  Verificar la conexión Wi-Fi.
5.  Verificar la conexión al broker MQTT.
6.  Comprobar la recepción de los seis topics en IoT MQTT Panel.
7.  Desconectar temporalmente un sensor y verificar que su estado pasa a
    `offline` cuando sus datos superan la antigüedad máxima.
8.  Reiniciar el ESP32 y verificar la recuperación de las conexiones.

## Limitaciones y ampliaciones futuras

-   El broker público no proporciona un historial de mediciones
    controlado por el proyecto.
-   Esta versión no incorpora base de datos ni dashboard web histórico.
-   La pantalla OLED SSD1306 podrá añadirse como módulo independiente.
-   La medición de CO₂ podrá incorporarse posteriormente mediante un
    SCD40 o SCD41.
-   Las lecturas del PMS5003 proceden de un sensor óptico y deben
    interpretarse considerando sus limitaciones, ubicación y condiciones
    de instalación.
-   No presentar PM2.5 como un AQI oficial sin aplicar el método, los
    períodos de promedio y los criterios correspondientes.

## Seguridad

El broker público y MQTT por el puerto 1883 sin cifrado son únicamente
para pruebas. Para producción se recomienda un broker privado o
administrado con autenticación, ACL y TLS. No incluir contraseñas en
documentación, capturas ni repositorios públicos.

------------------------------------------------------------------------

**Estado:** proyecto modular preparado para pruebas de compilación y
validación con el hardware físico. La compilación y el funcionamiento
deben verificarse en la instalación local de PlatformIO.

pio device monitor -p COM73 -b 115200