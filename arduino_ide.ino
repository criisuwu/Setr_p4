/*
* Copyright (C) 2022 by Roberto Calvo-Palomino
*
*
*  This programa is free software: you can redistribute it and/or modify
*  it under the terms of the GNU General Public License as published by
*  the Free Software Foundation, either version 3 of the License, or
*  (at your option) any later version.
*
*  This program is distributed in the hope that it will be useful,
*  but WITHOUT ANY WARRANTY; without even the implied warranty of
*  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
*  GNU General Public License for more details.
*
*  You should have received a copy of the GNU General Public License
*  along with RTL-Spec.  If not, see <http://www.gnu.org/licenses/>.
*
*   Authors: Roberto Calvo-Palomino <roberto.calvo [at] urjc [dot] es>
*/

// Subject: Sistemas Empotrados y de Tiempo Real
// Universidad Rey Juan Carlos, Spain

#include "FastLED.h"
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

uint32_t Color(uint8_t r, uint8_t g, uint8_t b)
{
  return (((uint32_t)r << 16) | ((uint32_t)g << 8) | b);
}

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

  String sendBuff;

  // To make this code works, remember that the switch S1 should be set to "CAM"
  while(1) {

    if (Serial.available()) {

      char c = Serial.read();
      sendBuff += c;
      
      if (c == '}')  {            
        Serial.print("Received data in serial port from ESP32: ");
        Serial.println(sendBuff);

        // Set Red Green to LED
        FastLED.showColor(Color(0, 255, 0));
        sendBuff = "";
        break;
      } 

    }
  }

}

void infrarojo(){
  int valueMid = 0;
  int valueDer = 0;
  int valueIzq = 0;
  valueDer = digitalRead(PIN_DER);  //lectura digital de pin
  valueIzq = digitalRead(PIN_IZQ);
  valueMid = digitalRead(PIN_MID);
 
  if (valueMid == HIGH && valueIzq == HIGH && valueDer == LOW) {
    analogWrite(PIN_Motor_PWMA, 50);     // velocidad derecha (0-255)
    analogWrite(PIN_Motor_PWMB, 0);     // velocidad izquierda (0-255)
  }
  else if(valueMid == HIGH && valueDer == HIGH && valueIzq == LOW){
    analogWrite(PIN_Motor_PWMA, 0);     // velocidad derecha (0-255)
    analogWrite(PIN_Motor_PWMB, 50);     // velocidad izquierda (0-255)
  }
  else if (valueIzq == HIGH && valueDer == LOW && valueMid == LOW) {
    analogWrite(PIN_Motor_PWMA, 150);     // velocidad derecha (0-255)
    analogWrite(PIN_Motor_PWMB, 0);     // velocidad izquierda (0-255)
  }
  else if (valueIzq == LOW && valueDer == HIGH && valueMid == LOW) {
    analogWrite(PIN_Motor_PWMA, 0);     // velocidad derecha (0-255)
    analogWrite(PIN_Motor_PWMB, 150);     // velocidad izquierda (0-255)
  }
  else if (valueIzq == LOW && valueDer == LOW && valueMid == HIGH) {
    analogWrite(PIN_Motor_PWMA, 150);     // velocidad derecha (0-255)
    analogWrite(PIN_Motor_PWMB, 150);     // velocidad izquierda (0-255)
  }
  delay(1000);
}

void distUltrasound(){
  digitalWrite(TriggerPin, LOW);  //para generar un pulso limpio ponemos a LOW 4us
  delayMicroseconds(4);
  digitalWrite(TriggerPin, HIGH);  //generamos Trigger (disparo) de 10us
  delayMicroseconds(10);
  digitalWrite(TriggerPin, LOW);

  long duration = pulseIn(EchoPin, HIGH);  //medimos el tiempo entre pulsos, en microsegundos
  
  long distanceCm = duration * 10 / 292/ 2;   //convertimos a distancia, en cm

  Serial.print("distancia ultrasonido: ");
  Serial.println(distanceCm);
  
  if (distanceCm <= 8){
    analogWrite(PIN_Motor_PWMA, 0);     // velocidad derecha (0-255)
    analogWrite(PIN_Motor_PWMB, 0);     // velocidad izquierda (0-255)
  }
  else{
    // analogWrite(PIN_Motor_PWMA, 150);     // velocidad derecha (0-255)
    // analogWrite(PIN_Motor_PWMB, 150);     // velocidad izquierda (0-255)

    //Aqui va el sensor infrarojo
    infrarojo();
  }
}

void loop () {  
  distUltrasound();

  delay(500);

}
