#include <SoftwareSerial.h>
#include "VoiceRecognitionV3.h"
#include "DFRobotDFPlayerMini.h"

VR myVR(10, 11);                   // RX, TX del Arduino
SoftwareSerial dfSerial(12, 13);   // RX (no usado), TX
DFRobotDFPlayerMini player;

// Registros entrenados en el módulo de voz
#define CMD_INICIAR   0   // "Iniciar baño"
#define CMD_TERMINAR  1   // "Terminar baño"
#define CMD_TIBIA     2   // "Agua tibia"
#define CMD_LUZ_ON    3   // "Prende luz"
#define CMD_LUZ_OFF   4   // "Apaga luz"

// Audios en la microSD
#define AUDIO_AGUA_100    1   // Sistema de agua al 100%
#define AUDIO_AGUA_50     2   // Recipiente al 50%
#define AUDIO_VACIO       3   // Recipiente de agua vacío
#define AUDIO_CALENTANDO  4   // Calentando agua, espere
#define AUDIO_TIBIA_LISTA 5   // Agua tibia lista

// LEDs (después serán los relays)
const int LED_REGADERA   = 6;
const int LED_CALENTADOR = 7;
const int LED_LUZ        = 8;

// Tiempo simulado de calentamiento (después lo reemplaza el DS18B20)
const unsigned long TIEMPO_CALENTAMIENTO = 8000;

bool calentando = false;
unsigned long inicioCalentamiento = 0;

uint8_t registros[] = {0, 1, 2, 3, 4};
uint8_t buf[64];

void setup() {
  Serial.begin(9600);

  pinMode(LED_REGADERA, OUTPUT);
  pinMode(LED_CALENTADOR, OUTPUT);
  pinMode(LED_LUZ, OUTPUT);
  digitalWrite(LED_REGADERA, LOW);
  digitalWrite(LED_CALENTADOR, LOW);
  digitalWrite(LED_LUZ, LOW);

  delay(2000);                     // el MP3 necesita leer la microSD
  dfSerial.begin(9600);
  player.begin(dfSerial, false);
  delay(1000);
  player.volume(20);

  myVR.begin(9600);
  myVR.listen();                   // el módulo de voz es el que escucha

  if (myVR.clear() == 0) Serial.println("Modulo de voz listo");
  else Serial.println("Error: modulo de voz no responde");

  if (myVR.load(registros, 5) >= 0) Serial.println("Comandos cargados");
  else Serial.println("Error al cargar comandos");
}

void loop() {
  int ret = myVR.recognize(buf, 50);

  if (ret > 0) {
    switch (buf[1]) {

      case CMD_INICIAR:
        Serial.println("INICIAR BANO -> bomba ON (agua normal)");
        calentando = false;
        digitalWrite(LED_CALENTADOR, LOW);
        digitalWrite(LED_REGADERA, HIGH);
        player.play(AUDIO_AGUA_100);
        break;

      case CMD_TERMINAR:
        Serial.println("TERMINAR BANO -> bomba y calentador OFF");
        calentando = false;
        digitalWrite(LED_REGADERA, LOW);
        digitalWrite(LED_CALENTADOR, LOW);
        break;

      case CMD_TIBIA:
        Serial.println("AGUA TIBIA -> calentando...");
        digitalWrite(LED_REGADERA, LOW);
        digitalWrite(LED_CALENTADOR, HIGH);
        calentando = true;
        inicioCalentamiento = millis();
        player.play(AUDIO_CALENTANDO);
        break;

      case CMD_LUZ_ON:
        Serial.println("PRENDE LUZ -> luz ON");
        digitalWrite(LED_LUZ, HIGH);
        break;

      case CMD_LUZ_OFF:
        Serial.println("APAGA LUZ -> luz OFF");
        digitalWrite(LED_LUZ, LOW);
        break;
    }
  }

  // Simulación: terminó de calentar
  if (calentando && (millis() - inicioCalentamiento >= TIEMPO_CALENTAMIENTO)) {
    calentando = false;
    Serial.println("Temperatura alcanzada -> calentador OFF, bomba ON");
    digitalWrite(LED_CALENTADOR, LOW);
    player.play(AUDIO_TIBIA_LISTA);
    digitalWrite(LED_REGADERA, HIGH);
  }
}