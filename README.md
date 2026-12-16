# Blog de la practica 4 de la asignautra de Sistemas empotrados y tiempo real de la carrera de ingenieria de robotica movil de la universidad rey juan carlos
## Practica realizada por: Luna Pérez Moreno y Cristina Homobono Fernández
### Primeros pasos
Antes de comenzar de lleno con la practica, lo primero que hacemos es leer con mucha atención y cuidado la guia dada. Junto con ello lo que hacemos es realizar las instalaciones correspondientes de librerias y de placas en el ordenador (dado que es un ordenador personal y no los del laboratorio). Una vez temenos todo instalado pasamos a las verficiaciones.\
\
El primer dia lo primero que hemos realizado es verificar que el coche funcionara bien, para ser exactos lo primero que verificamos ha sido la conectividad entre la placa _Arduino_ y el _ESP_. Para realizar las pruebas usamos el código que se nos da en el propio blog de la practica. Hacemos uso del código del **WIFI** y vemos que efectivamente se nos devuleve la IP. Por lo que sabemos que el WIFI de la placa funciona bien y que la conectividad al WIFI tambien funciona.\
Durante el proceso de prueba vimos que nos daban errores de conectividad de puertos (no teniamos conectado bien el robot) e incluso problemas con la conectividad de la placa (esto se debia a que no habiamos cambiado el _switch_ a modo **CAM** y seguia en modo **UPLOAD**).\
\
El segundo dia decidimos empezar por lo que seria lo que consideramos lo más complicado del proyecto: el **MQTT**. Para ello primero miramos posible información sobre el uso de esta libreria en el propio repositorio de la libreria, pero debido a la escasez de ejemplos y de explicaciones, decidimos recurrir a la busqueda por internet para encontrar información sobre el funcionamiento y su uso. Durante la busqueda damos con una web [Adafruit](https://learn.adafruit.com/mqtt-adafruit-io-and-you/arduino-plus-library-setup) que también tiene una guia introductiva [GUIA](https://learn.adafruit.com/mqtt-adafruit-io-and-you/intro-to-adafruit-mqtt). Gracias a esas dos paguinas web logramos verificar y crear las funciones para las verificaciones y la trasmisión de mensajes con ***MQTT**. De momento seguimos mirando como funciona la transmisión de mensajes.

Como se complicaba lo de los mensajes hemos hecho primero lo basico del siguelineas de toda la vida

[FreeRTOs guia google](https://www.luisllamas.es/freertos-en-arduino-esp32-integracion/)\
[FreeRTOs guia apuntes](https://www.freertos.org/Documentation/00-Overview)\
La info del FreeRTOS tambien la sacamos de los apuntes dados en clase.\
Cogimos refencia para poder programar el FreeRTOS tambien de [FreeRTOs ejemplo](https://github.com/feilipu/avrfreertos/blob/master/DogBot/main.c)\
[FreeRTOs repo con ejemplos](https://github.com/feilipu/avrfreertos/tree/master)\
[Infrarojos](https://www.luisllamas.es/detectar-obstaculos-con-sensor-infrarrojo-y-arduino/)\
[Ejemplo Queue](https://github.com/feilipu/Arduino_FreeRTOS_Library/blob/master/examples/ArrayQueue/ArrayQueue.ino)\
\
Hoy gestionamos la parte basica del siguelineas y ademas hemos empezado con la implementacion de las tareas del FreeRTOS.
