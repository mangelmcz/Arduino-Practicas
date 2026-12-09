#include <SoftwareSerial.h>
#include "VoiceRecognitionV3.h"

VR myVR(10, 11);   // RX, TX del Arduino

// Registros entrenados
#define CMD_INICIAR   0   // "Iniciar baño"
#define CMD_TERMINAR  1   // "Terminar baño"
#define CMD_TIBIA     2   // "Agua tibia"
#define CMD_LUZ_ON    3   // "Prende luz"
#define CMD_LUZ_OFF   4   // "Apaga luz"

const int LED_REGADERA   = 6;
const int LED_CALENTADOR = 7;
const int LED_LUZ        = 8;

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

  myVR.begin(9600);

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
        Serial.println("INICIAR BANO -> regadera ON");
        digitalWrite(LED_REGADERA, HIGH);
        break;

      case CMD_TERMINAR:
        Serial.println("TERMINAR BANO -> regadera y calentador OFF");
        digitalWrite(LED_REGADERA, LOW);
        digitalWrite(LED_CALENTADOR, LOW);
        break;

      case CMD_TIBIA:
        Serial.println("AGUA TIBIA -> calentador ON");
        digitalWrite(LED_CALENTADOR, HIGH);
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
}