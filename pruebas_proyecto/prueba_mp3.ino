#include <SoftwareSerial.h>
#include "DFRobotDFPlayerMini.h"

SoftwareSerial dfSerial(12, 13);   // RX (no usado), TX
DFRobotDFPlayerMini player;

const int TOTAL_AUDIOS = 5;

void setup() {
  Serial.begin(9600);
  dfSerial.begin(9600);

  // false = no espera respuesta del modulo (solo le enviamos ordenes)
  player.begin(dfSerial, false);
  delay(1000);

  player.volume(20);   // volumen de 0 a 30
  Serial.println("Prueba del modulo MP3 iniciada");
}

void loop() {
  for (int i = 1; i <= TOTAL_AUDIOS; i++) {
    Serial.print("Reproduciendo audio ");
    Serial.println(i);

    player.play(i);
    delay(5000);               // espera para que termine el audio
  }

  Serial.println("--- Fin de la lista, repitiendo ---");
  delay(2000);
}