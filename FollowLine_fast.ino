/*--------------------------------------------------------------*/
/*               Practica 4 de robotica movil                   */
/*--------------------------------------------------------------*/
/* Coche siguelineas con implementación de MQTT, Wifi y FreeRTOS*/
/* Practica realizada por: Luna Perez Moreno y                  */
/*  Cristina Homobono Fernández                                 */
/* Fecha: 21/12/2026                                            */
/*--------------------------------------------------------------*/
/*                                                              */
/*                    Archivo del Arduino                       */
/*                                                              */
/*--------------------------------------------------------------*/
  
#include <Arduino_FreeRTOS.h>
#include <queue.h>
#include "FastLED.h"

// ---------------- Pines ----------------
#define PIN_RBGLED 4
#define NUM_LEDS 1
CRGB leds[NUM_LEDS];

#define TRIG_PIN 13
#define ECHO_PIN 12

#define PIN_IZQ A2
#define PIN_MID A1
#define PIN_DER A0

#define PIN_Motor_STBY  3
#define PIN_Motor_AIN_1 7   // derecha: HIGH adelante
#define PIN_Motor_PWMA  5
#define PIN_Motor_BIN_1 8   // izquierda: HIGH adelante
#define PIN_Motor_PWMB  6

// ---------------- Parámetros a ajustar en pista ----------------
const int  UMBRAL_LINEA   = 700;
const int  NIVEL_BLANCO   = 200;
const int  VEL_BASE       = 190;  // velocidad en recta
const int  VEL_MAX        = 210;
const long KP_NUM = 12, KP_DEN = 100;   // Kp = 0.12
const long KD_NUM = 30, KD_DEN = 100;   // Kd = 0.30
const int  VEL_BUSQUEDA   = 120;  // giro sobre sí mismo buscando la línea
const unsigned long MS_PERDIDA = 30; // sin ver línea este tiempo mandamos LINE_LOST
const int  DIST_DETECCION = 11;   // La distancia de frenado esta en 11 debido a la inercia del coche
const int  MS_FRENO       = 40;   // pulso de marcha atrás para frenar (0 = sin freno activo)

const TickType_t PERIODO_SL = 1;   // ~15 ms
const TickType_t PERIODO_US = 2;   // ~30 ms

// ---------------- Estado compartido ----------------
struct Evento { char tipo; long valor; bool conValor; };
QueueHandle_t colaEventos;

volatile bool vueltaTerminada = false;
volatile unsigned long lecturasTotales = 0;
volatile unsigned long lecturasConLinea = 0;
unsigned long inicioVuelta = 0;

// ---------------- Utilidades ----------------
void enviar(char tipo) {
  Evento e = { tipo, 0, false };
  xQueueSend(colaEventos, &e, 0);    // nunca bloquea al que llama
}
void enviar(char tipo, long valor) {
  Evento e = { tipo, valor, true };
  xQueueSend(colaEventos, &e, 0);
}

// Velocidad con signo
void motores(int der, int izq) {
  der = constrain(der, -255, 255);
  izq = constrain(izq, -255, 255);
  digitalWrite(PIN_Motor_AIN_1, der >= 0 ? HIGH : LOW);
  digitalWrite(PIN_Motor_BIN_1, izq >= 0 ? HIGH : LOW);
  analogWrite(PIN_Motor_PWMA, abs(der));
  analogWrite(PIN_Motor_PWMB, abs(izq));
}

void ledColor(bool verde) {
  static int8_t ultimo = -1;          // solo refresca si cambia
  if (ultimo == (int8_t)verde) return;
  ultimo = verde;
  FastLED.showColor(verde ? CRGB(0, 255, 0) : CRGB(255, 0, 0));
}

long medirDistanciaCm() {
  vTaskSuspendAll();                  // que nadie interrumpa pulseIn (mide contando ciclos)
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(4);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  long dur = pulseIn(ECHO_PIN, HIGH, 6000);
  xTaskResumeAll();
  return (dur == 0) ? 999 : dur * 10 / 292 / 2;
}

// ============================================================
// TAREA: sigue línea
// ============================================================
void tareaSigueLinea(void *) {
  TickType_t ultimo = xTaskGetTickCount();
  long errorPrevio = 0;
  bool buscando = false;
  bool perdiendo = false;
  unsigned long tSinLinea = 0;

  for (;;) {
    if (vueltaTerminada) {
      motores(0, 0);
      int i = analogRead(PIN_IZQ), m = analogRead(PIN_MID), d = analogRead(PIN_DER);
      ledColor(i >= UMBRAL_LINEA || m >= UMBRAL_LINEA || d >= UMBRAL_LINEA);
      vTaskDelayUntil(&ultimo, PERIODO_SL);
      continue;
    }

    int i = analogRead(PIN_IZQ);
    int m = analogRead(PIN_MID);
    int d = analogRead(PIN_DER);
    bool hayLinea = (i >= UMBRAL_LINEA || m >= UMBRAL_LINEA || d >= UMBRAL_LINEA);

    lecturasTotales++;
    if (hayLinea) lecturasConLinea++;
    ledColor(hayLinea);

    if (hayLinea) {
      if (buscando) {                 // recuperada tras LINE_LOST
        buscando = false;
        enviar('X');                  // STOP_LINE_SEARCH
        enviar('F');                  // LINE_FOUND
      }
      perdiendo = false;

      // Posición continua de la línea
      long li = max(0, i - NIVEL_BLANCO);
      long lm = max(0, m - NIVEL_BLANCO);
      long ld = max(0, d - NIVEL_BLANCO);
      long suma = li + lm + ld;
      long error = (suma > 0) ? (ld - li) * 1000 / suma : errorPrevio;

      long corr = error * KP_NUM / KP_DEN + (error - errorPrevio) * KD_NUM / KD_DEN;
      errorPrevio = error;

      // Línea a la derecha (error > 0) => izquierda más rápida que derecha
      int vDer = constrain(VEL_BASE - corr, 0, VEL_MAX);
      int vIzq = constrain(VEL_BASE + corr, 0, VEL_MAX);
      motores(vDer, vIzq);
    } else {
      if (!perdiendo) {               // primera lectura sin línea
        perdiendo = true;
        tSinLinea = millis();
      }
      if (!buscando && millis() - tSinLinea >= MS_PERDIDA) {
        buscando = true;
        enviar('L');                  // LINE_LOST
        enviar('I');                  // INIT_LINE_SEARCH
      }
      if (errorPrevio >= 0) motores(-VEL_BUSQUEDA, VEL_BUSQUEDA);
      else                  motores(VEL_BUSQUEDA, -VEL_BUSQUEDA);
    }
    vTaskDelayUntil(&ultimo, PERIODO_SL);
  }
}

// ============================================================
// TAREA: ultrasonido / fin de vuelta
// ============================================================
void tareaUltrasonido(void *) {
  TickType_t ultimo = xTaskGetTickCount();

  for (;;) {
    long dist = medirDistanciaCm();

    if (dist <= DIST_DETECCION) {
      unsigned long tiempo = millis() - inicioVuelta;
      vueltaTerminada = true;         // la tarea sigue línea deja de mover motores

      if (MS_FRENO > 0) {
        motores(-150, -150);
        vTaskDelay(pdMS_TO_TICKS(MS_FRENO) > 0 ? pdMS_TO_TICKS(MS_FRENO) : 1);
      }
      motores(0, 0);

      vTaskDelay(pdMS_TO_TICKS(300)); // como ya ha parado medimos la distancia real final
      long distFinal = medirDistanciaCm();

      unsigned long tot = lecturasTotales, con = lecturasConLinea;
      long decimas = (tot > 0) ? (long)(con * 1000UL / tot) : 0;

      enviar('O', distFinal);         // OBSTACLE_DETECTED
      enviar('E', (long)tiempo);      // END_LAP
      enviar('V', decimas);           // VISIBLE_LINE

      vTaskSuspend(NULL);             // Como ha terminado la vuelta esta tarea ya no es necesaria
    }

    vTaskDelayUntil(&ultimo, PERIODO_US);
  }
}

// ============================================================
// TAREA: comunicación serie con el ESP32
// ============================================================
void tareaComunicacion(void *) {
  Evento e;
  for (;;) {
    if (xQueueReceive(colaEventos, &e, portMAX_DELAY) == pdTRUE) {
      Serial.print('{');
      Serial.print(e.tipo);
      if (e.conValor) { Serial.print(':'); Serial.print(e.valor); }
      Serial.print('}');
    }
  }
}

// ============================================================
void esperarESP() {
  // El coche no empiza hasta que no se verifique la conectividad del ESP32 y del MQTT
  String buff;
  for (;;) {
    if (Serial.available()) {
      char c = Serial.read();
      if (c == '{') buff = "";
      buff += c;
      if (c == '}') {
        if (buff == "{READY}") return;
        buff = "";
      }
    }
  }
}

void setup() {
  Serial.begin(9600);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  digitalWrite(TRIG_PIN, LOW);

  pinMode(PIN_Motor_STBY, OUTPUT);
  pinMode(PIN_Motor_AIN_1, OUTPUT);
  pinMode(PIN_Motor_PWMA, OUTPUT);
  pinMode(PIN_Motor_BIN_1, OUTPUT);
  pinMode(PIN_Motor_PWMB, OUTPUT);
  motores(0, 0);                      // Dejamos el coche quieto hasta que empiece la vuelta
  digitalWrite(PIN_Motor_STBY, HIGH);

  FastLED.addLeds<NEOPIXEL, PIN_RBGLED>(leds, NUM_LEDS);
  FastLED.setBrightness(20);
  FastLED.showColor(CRGB(255, 0, 0));

  colaEventos = xQueueCreate(20, sizeof(Evento));

  esperarESP();
  while (Serial.available()) Serial.read();

  // START_LAP justo antes de empezar
  Serial.print("{S}");
  Serial.flush();
  inicioVuelta = millis();

  xTaskCreate(tareaUltrasonido,  "US",  160, NULL, 3, NULL);
  xTaskCreate(tareaSigueLinea,   "SL",  200, NULL, 2, NULL);
  xTaskCreate(tareaComunicacion, "COM", 160, NULL, 1, NULL);
}

void loop() {
}
