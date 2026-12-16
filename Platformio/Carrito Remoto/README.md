# Proyecto: Carrito Control Remoto
## ¿De qué se trata?
El proyecto se trata de un carrito teledirigido, donde utilicé ArduinoIDE como entorno de programación. 

![Montaje](Montaje.jpg)

[Documentacion](https://docs.google.com/document/d/1aMYoQUMjBTadLjUvbTyrKoJ0-VDB7JawRn_wn0RsQFA/edit?tab=t.0)

## ¿Cómo lo lograste? 
Implementé una interfaz gráfica remota mediante la aplicación RemoteXY, diseñando un control personalizado en el teléfono (joystick, botones) con conexión WiFi. 

## ¿Qué hace el proyecto? 
El carrito no solo logra un desplazamiento preciso, sino que integra múltiples funcionalidades adicionales: 
- Claxon 
- Luces intermitentes 
- Luces delanteras y traseras 
- Modo seguidor de línea 

Además de la programación, realicé el diseño de circuitos electrónicos usando KiCad con tecnología THT, abarcando desde el esquemático hasta el PCB.

## ¿Qué aprendiste? 
Este fue mi primer proyecto intermedio con ArduinoIDE. Aqui aprendí: 

### Flags (Bandera)

## Recursos utilizados
### Interfaz gráfica
  Lo utilizamos para diseñar la interfaz gráfica del control remoto en celular y asignar el tipo de técnologia de conexion, sea Bluethooth o Wifi.
  
- [RemoteXY](https://remotexy.com/)
- [Dabble](https://play.google.com/store/apps/details?id=io.dabbleapp&hl=es_DO)

### Videos
- [ESP32 y RemoteXY](https://www.youtube.com/watch?v=mrl4yeBmnHo)
- [Curso de ESP32](https://www.youtube.com/playlist?list=PLCTD_CpMeEKTvjzabAvLGHakg-ql6t0q6)

### Huellas
- [Snapeda](https://www.snapeda.com/)
  

# Placa: ESP32
## Pines
- Pines que no deberia usar
   Flash externo: 6-11
   UART: 1, 3
   No existen fisicamente: 20, 24, 28, 29, 30, 31 

- Pines de funcion unica
   Solo entrada: 34-39
   Salida (recomendable): 2, 15

- Ojo
    Pin 0, 2, 12 y 15 presenta problemas en arranque del ESP32. No usar de inmediato. 
    Pin 2 incluye encendido de LED interno. 
