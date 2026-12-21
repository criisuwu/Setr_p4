/*--------------------------------------------------------------*/
/*               Practica 4 de robotica movil                   */
/*--------------------------------------------------------------*/
/* Coche siguelineas con implementación de MQTT, Wifi y FreeRTOS*/
/* Practica realizada por: Luna Perez Moreno y                  */
/*  Cristina Homobono Fernández                                 */
/* Fecha: 21/12/2026                                            */
/*--------------------------------------------------------------*/
/*                                                              */
/*                    Archivo del ESP32                         */
/*                                                              */
/*--------------------------------------------------------------*/

#include <WiFi.h>
#include "Adafruit_MQTT.h"
#include "Adafruit_MQTT_Client.h"

// ---------------- Configuración ----------------
const char* ssid = "eduroam";

#define EAP_ANONYMOUS_IDENTITY "20220719anonymous@urjc.es"
#define EAP_IDENTITY           "l.perezmo.2023@alumnos.urjc.es"
#define EAP_USERNAME           "l.perezmo.2023@alumnos.urjc.es"
#define EAP_PASSWORD           "CocoL2005#"

#define TEAM_NAME "RobotiKas"
#define TEAM_ID   "19"

#define MQTT_SERVER "193.147.79.117"
#define MQTT_PORT   21883
#define MQTT_TOPIC  "/SETR/2026/19/"

// Serial2 hacia el Arduino (igual que en el ejemplo SerialESP)
#define RXD2 33
#define TXD2 4

#define WIFI_TIMEOUT_MS 20000

WiFiClient client;
Adafruit_MQTT_Client mqtt(&client, MQTT_SERVER, MQTT_PORT);
Adafruit_MQTT_Publish topic(&mqtt, MQTT_TOPIC);

bool vueltaEnCurso = false;
bool arduinoArrancado = false;
unsigned long inicioVuelta = 0;
unsigned long siguientePing = 0;
String buff;

// ---------------- WiFi ----------------
void iniciarWiFi() {
  WiFi.disconnect(true);
  WiFi.mode(WIFI_STA);
  delay(100);
  WiFi.begin(ssid, WPA2_AUTH_PEAP, EAP_IDENTITY, EAP_USERNAME, EAP_PASSWORD);
}

void escanearRedes() {
  Serial.println(F("Escaneando redes..."));
  int n = WiFi.scanNetworks();
  Serial.printf("Redes encontradas: %d\n", n);
  for (int i = 0; i < n; i++) {
    Serial.printf("  %s (%d dBm)\n", WiFi.SSID(i).c_str(), WiFi.RSSI(i));
  }
  WiFi.scanDelete();
}

void conectarWiFi() {
  if (WiFi.status() == WL_CONNECTED) return;

  Serial.print(F("Connecting to network: "));
  Serial.println(ssid);
  iniciarWiFi();

  unsigned long t0 = millis();
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(WiFi.status());
    if (millis() - t0 > WIFI_TIMEOUT_MS) {
      Serial.println(F("\nTimeout, reintentando..."));
      iniciarWiFi();
      t0 = millis();
    }
  }
  Serial.println();
  Serial.println(F("WiFi is connected!"));
  Serial.print(F("IP address: "));
  Serial.println(WiFi.localIP());
}

// ---------------- MQTT ----------------
// Devuelve true si queda conectado.
bool conectarMQTT(uint8_t intentos = 3) {
  if (mqtt.connected()) return true;
  if (WiFi.status() != WL_CONNECTED) return false;

  Serial.print(F("Conectando MQTT... "));
  while (intentos--) {
    int8_t ret = mqtt.connect();
    if (ret == 0) {
      Serial.println(F("OK"));
      return true;
    }
    Serial.println(mqtt.connectErrorString(ret));
    mqtt.disconnect();
    delay(1000);
  }
  return false;
}

// ---------------- Publicación ----------------
void publicar(const String& action, const String& extra = "") {
  String json = String("{\"team_name\":\"" TEAM_NAME "\",\"id\":\"" TEAM_ID "\",\"action\":\"") + action + "\"";
  if (extra.length()) json += "," + extra;
  json += "}";

  conectarMQTT();
  bool ok = topic.publish(json.c_str());
  Serial.print(ok ? "MQTT -> " : "MQTT FALLO -> ");
  Serial.println(json);
}

void procesarMensaje(const String& msg) {
  // msg lee el char, si es:  S inicio de vuelta
  //                          L linea perdida
  //                          I inicio de busqueda
  //                          X se para la busqueda
  //                          F linea encontrada
  //                          O obstaculo detectado (este se recibe tambien con la distancia hasta el obstaculo)
  //                          E vuelta terminada (Se envia tambien con el tiempo de vuelta)
  //                          V cuanta linea ha visto (si se pierde baja el porcentaje)
  
  char tipo = msg.charAt(0);
  long valor = (msg.length() > 2) ? msg.substring(2).toInt() : 0;

  switch (tipo) {
    case 'S':
      arduinoArrancado = true;
      vueltaEnCurso = true;
      inicioVuelta = millis();
      siguientePing = inicioVuelta;   // el primer PING es en t = 0
      publicar("START_LAP");
      break;
    case 'L': publicar("LINE_LOST"); break;
    case 'I': publicar("INIT_LINE_SEARCH"); break;
    case 'X': publicar("STOP_LINE_SEARCH"); break;
    case 'F': publicar("LINE_FOUND"); break;
    case 'O': publicar("OBSTACLE_DETECTED", "\"distance\":" + String(valor)); break;
    case 'E':
      vueltaEnCurso = false;
      publicar("END_LAP", "\"time\":" + String(valor));
      break;
    case 'V': {
      char num[12];
      snprintf(num, sizeof(num), "%.2f", valor / 10.0);   // para calcularlo con décimas de % -> 90.50
      publicar("VISIBLE_LINE", "\"value\":" + String(num));
      break;
    }
    default:
      Serial.print(F("Mensaje desconocido del Arduino: "));
      Serial.println(msg);
  }
}

// ---------------- Setup / loop ----------------
void setup() {
  Serial.begin(115200);                            // trazas por USB
  Serial2.begin(9600, SERIAL_8N1, RXD2, TXD2);     // Arduino UNO
  delay(10);

  WiFi.mode(WIFI_STA);
  escanearRedes();          // comprueba que se ve "eduroam" y con qué señal
  conectarWiFi();

  while (!conectarMQTT()) {
    Serial.println(F("Reintentando MQTT..."));
  }
}

void loop() {
  yield();

  unsigned long ahora = millis();

  // Reconexión en caso de fallo
  if (WiFi.status() != WL_CONNECTED) conectarWiFi();
  conectarMQTT(1);

  // Avisar al Arduino de que puede empezar
  static unsigned long ultimoReady = 0;
  if (!arduinoArrancado && mqtt.connected() && ahora - ultimoReady >= 1000) {
    ultimoReady = ahora;
    Serial2.print("{READY}");
  }

  //  procesamiento de mensajes del Arduino
  while (Serial2.available()) {
    char c = Serial2.read();
    if (c == '{') { buff = ""; continue; }
    if (c == '}') { procesarMensaje(buff); buff = ""; continue; }
    if (buff.length() < 20) buff += c;
  }

  // PING cada 4 s durante la vuelta
  if (vueltaEnCurso && (long)(ahora - siguientePing) >= 0) {
    publicar("PING", "\"time\":" + String(ahora - inicioVuelta));
    siguientePing += 4000;
  }

  // Mantener viva la conexión MQTT fuera de la vuelta
  static unsigned long ultimoKeepAlive = 0;
  if (!vueltaEnCurso && ahora - ultimoKeepAlive > 10000) {
    ultimoKeepAlive = ahora;
    if (!mqtt.ping()) mqtt.disconnect();
  }
}
