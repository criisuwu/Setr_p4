//Includes
#include <Arduino_FreeRTOS.h>
#include "FastLED.h"

//----------------DEFINICIONES-------------------
//LED
#define PIN_RBGLED 4
#define NUM_LEDS 1
CRGB leds[NUM_LEDS];

//Ultrasonido
#define TriggerPin 13  
#define EchoPin 12  

//Sensor Infra-Rojo
#define PIN_IZQ   A2
#define PIN_MID A1
#define PIN_DER  A0

//Motores
// Enable/Disable motor control.
//  HIGH: motor control enabled
//  LOW: motor control disabled
#define PIN_Motor_STBY 3

// Group A Motors (Right Side)
// PIN_Motor_AIN_1: Digital output. HIGH: Forward, LOW: Backward
#define PIN_Motor_AIN_1 7
// PIN_Motor_PWMA: Analog output [0-255]. It provides speed.
#define PIN_Motor_PWMA 5

// Group B Motors (Left Side)
// PIN_Motor_BIN_1: Digital output. HIGH: Forward, LOW: Backward
#define PIN_Motor_BIN_1 8
// PIN_Motor_PWMB: Analog output [0-255]. It provides speed.
#define PIN_Motor_PWMB 6

volatile bool obstaculo = false;

//----------------FUNCIONE LED-------------------
// Color del LED
uint32_t Color(uint8_t r, uint8_t g, uint8_t b)
{
  return (((uint32_t)r << 16) | ((uint32_t)g << 8) | b);
}

//============================================
//===================TAREAS===================
//============================================

//------------------TAREA 1. INFRAROJO-----------------
void infrarojo(void *pvParameters){

  TickType_t ultimaEjecucion = xTaskGetTickCount();

  const int umbral = 700;     // Ajusta este valor según tus lecturas (0 a 1023)

  for(;;){ 
    int valueDer = analogRead(PIN_DER);  //lectura analogica de pin
    int valueIzq = analogRead(PIN_IZQ);
    int valueMid = analogRead(PIN_MID);
    Serial.print("infrarojo izq: ");
    Serial.println(valueIzq);
    Serial.print("Infrarojo der: ");
    Serial.println(valueDer);
    Serial.print("Infrarojo mid: ");
    Serial.println(valueMid);

    if(obstaculo){
        analogWrite(PIN_Motor_PWMA, 0);     // velocidad derecha (0-255)
        analogWrite(PIN_Motor_PWMB, 0);     // velocidad izquierda (0-255)
    }
    else if (valueMid >= umbral && valueIzq >= umbral && valueDer < umbral) {
      analogWrite(PIN_Motor_PWMA, 50);     // velocidad derecha (0-255)
      analogWrite(PIN_Motor_PWMB, 30);     // velocidad izquierda (0-255)
    }
    else if(valueMid >= umbral && valueDer >= umbral && valueIzq < umbral){
      analogWrite(PIN_Motor_PWMA, 30);     // velocidad derecha (0-255)
      analogWrite(PIN_Motor_PWMB, 50);     // velocidad izquierda (0-255)
    }
    else if (valueIzq >= umbral && valueDer < umbral && valueMid < umbral) {
      analogWrite(PIN_Motor_PWMA, 50);     // velocidad derecha (0-255)
      analogWrite(PIN_Motor_PWMB, 0);     // velocidad izquierda (0-255)
    }
    else if (valueIzq < umbral && valueDer >= umbral && valueMid < umbral) {
      analogWrite(PIN_Motor_PWMA, 0);     // velocidad derecha (0-255)
      analogWrite(PIN_Motor_PWMB, 50);     // velocidad izquierda (0-255)
    }
    else if (valueIzq < umbral && valueDer < umbral && valueMid >= umbral) {
      analogWrite(PIN_Motor_PWMA, 100);     // velocidad derecha (0-255)
      analogWrite(PIN_Motor_PWMB, 100);     // velocidad izquierda (0-255)
    }
    else{
      analogWrite(PIN_Motor_PWMA, 0);     // velocidad derecha (0-255)
      analogWrite(PIN_Motor_PWMB, 0);     // velocidad izquierda (0-255)
    }
    vTaskDelayUntil(&ultimaEjecucion, pdMS_TO_TICKS(30));
  }
}

//------------------TAREA 2. ULTRASONIDO-----------------
void distUltrasound(void *pvParameters){

  TickType_t ultimaEjecucion = xTaskGetTickCount();

  for(;;){
    digitalWrite(TriggerPin, LOW);  //para generar un pulso limpio ponemos a LOW 4us
    delayMicroseconds(4);
    digitalWrite(TriggerPin, HIGH);  //generamos Trigger (disparo) de 10us
    delayMicroseconds(10);
    digitalWrite(TriggerPin, LOW);

    long duration = pulseIn(EchoPin, HIGH, 20000);
    long distanceCm = (duration == 0) ? 999 : duration * 10 / 292 / 2;

    Serial.print("distancia ultrasonido: ");
    Serial.println(distanceCm);
    
    obstaculo = (distanceCm <= 8);

    vTaskDelayUntil(&ultimaEjecucion, pdMS_TO_TICKS(60));
  }
}
//----------------SETUP-------------------
void setup() {

  Serial.begin(9600);
  delay(1000);

  //Ultrasonido
  pinMode(TriggerPin, OUTPUT);
  pinMode(EchoPin, INPUT); 
  digitalWrite(TriggerPin, LOW);

  //Motor
  pinMode(PIN_Motor_STBY, OUTPUT);
  pinMode(PIN_Motor_AIN_1, OUTPUT);
  pinMode(PIN_Motor_PWMA, OUTPUT);
  pinMode(PIN_Motor_BIN_1, OUTPUT);
  pinMode(PIN_Motor_PWMB, OUTPUT);

  //Sensor infrarojos
  pinMode(PIN_IZQ , INPUT);
  pinMode(PIN_DER , INPUT);
  pinMode(PIN_MID , INPUT);

  digitalWrite(PIN_Motor_STBY, HIGH);   // habilitar driver

  digitalWrite(PIN_Motor_AIN_1, HIGH);  // derecha adelante
  digitalWrite(PIN_Motor_BIN_1, HIGH);  // izquierda adelante

  analogWrite(PIN_Motor_PWMA, 50);     // velocidad derecha (0-255)
  analogWrite(PIN_Motor_PWMB, 50);     // velocidad izquierda (0-255)

  FastLED.addLeds<NEOPIXEL, PIN_RBGLED>(leds, NUM_LEDS);
  FastLED.setBrightness(20);
  

  // Set Red Color to LED
  FastLED.showColor(Color(255, 0, 0));
  delay(1000);

  //Inicializar tareas
  xTaskCreate(infrarojo, "IR", 256, NULL, 2, NULL);
  xTaskCreate(distUltrasound, "US", 256, NULL, 1, NULL);
}

//----------------BUCLE PRINCIPAL-------------------
void loop () {  
}
