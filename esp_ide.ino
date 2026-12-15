#include <Adafruit_MQTT.h>
#include <Adafruit_MQTT_Client.h>
#include <Adafruit_MQTT_FONA.h>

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

//Config del grupo
String TEAM_NAME = "RobotiKas";
String TEAM_ID   = "19";

// Define specific pins for Serial2.
#define RXD2 33
#define TXD2 4

#define MQTT_TOPIC       "/SETR/2026/19/"

#include <WiFi.h> //Wifi library

//MQTT
#define MQTT_SERVER "193.147.79.117"
#define MQTT_PORT   21883
#define MQTT_USER   ""
#define MQTT_PASS   ""

WiFiClient client;
Adafruit_MQTT_Client mqtt(&client, MQTT_SERVER, MQTT_PORT, MQTT_USER, MQTT_PASS);
Adafruit_MQTT_Publish eventPub = Adafruit_MQTT_Publish(&mqtt, MQTT_TOPIC); //Cambiar el nombre


// Recommendation. The following information is sensitive. Better
// if you save those variables in a different header file and make sure that
// new file is not pushed at any github public repository
#define EAP_ANONYMOUS_IDENTITY "20220719anonymous@urjc.es" // leave as it is
#define EAP_IDENTITY "l.perezmo.2023@alumnos.urjc.es"    // Use your URJC email
#define EAP_PASSWORD "CocoL2005#"            // User your URJC password
#define EAP_USERNAME "l.perezmo.2023@alumnos.urjc.es"    // Use your URJC email

//SSID NAME
const char* ssid = "eduroam"; // eduroam SSID

bool MQTT_connect() {
  if (mqtt.connected()) {
    return true;
  }
  Serial.println("DEBUG: Conectando a MQTT...");

  int8_t ret;
  uint8_t retries = 5;

  while ((ret = mqtt.connect()) != 0 && retries > 0) {
    Serial.println("DEBUG: " + String(mqtt.connectErrorString(ret)));
    Serial.println("DEBUG: Reintentando en 2 segundos...");
    mqtt.disconnect();
    delay(2000);
    retries--;
  }
  if (mqtt.connected()) {
    Serial.println("DEBUG: MQTT OK");
    return true;
  }
  Serial.println("DEBUG: MQTT FALLO");
  return false;
}

void publishEvent(const String& action, const String& extra = "") {
  if (!MQTT_connect()) {
    Serial.println("DEBUG: publishEvent abortado, MQTT no conectado"); //Cambiar
    return;
  }
  String json = "{\"team_name\":\"" + TEAM_NAME + "\",\"id\":\"" + TEAM_ID + "\",\"action\":\"" + action + "\"";
  if (extra.length() > 0) {
    json += "," + extra;
  }
  json += "}";

  Serial.println("DEBUG: publicando -> " + json);

  if (!eventPub.publish(json.c_str())) {
    Serial.println("DEBUG: ERROR al publicar");
  } else {
    Serial.println("DEBUG: publicado OK");
  }
}

void arduinoMsg(const String& msg){
  Serial.println("Mensaje del Arduino: " + msg);

  
}

void setup() {

  // Regular serial connection to show traces for debug porpuses
  Serial.begin(9600);

  // Serial port to communicate with Arduino UNO
  Serial2.begin(9600, SERIAL_8N1, RXD2, TXD2);
  
  delay(5000);
  
  Serial2.print("{ 'test': " + String(millis()) + " }");
  Serial.print("Messase sent! to Arduino");

  delay(10);
  Serial.print(F("Connecting to network: "));
  Serial.println(ssid);
  WiFi.disconnect(true); 

  WiFi.begin(ssid, WPA2_AUTH_PEAP, EAP_IDENTITY, EAP_USERNAME, EAP_PASSWORD); 

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(F("."));
  }
  Serial.println("");
  Serial.println(F("WiFi is connected!"));
  Serial.println(F("IP address set: "));
  Serial.println(WiFi.localIP()); //print LAN IP
}

String sendBuff;

void loop() {

  // We always check if there is data in the serial buffer (max: 64 bytes)

  yield();

  MQTT_connect();
  if (Serial2.available()) {

    char c = Serial2.read();
    sendBuff += c;
    
    if (c == '}')  {            
      //Serial.print("Received data in serial port from Arduino: ");
      //Serial.println(sendBuff);

      sendBuff = "";
    } 


  }
}