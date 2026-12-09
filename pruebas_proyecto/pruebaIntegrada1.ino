#include <SoftwareSerial.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include "VoiceRecognitionV3.h"
#include "DFRobotDFPlayerMini.h"

VR myVR(10, 11);
SoftwareSerial dfSerial(12, 13);
DFRobotDFPlayerMini player;
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Comandos de voz (registros)
#define CMD_INICIAR   0
#define CMD_TERMINAR  1
#define CMD_TIBIA     2
#define CMD_LUZ_ON    3
#define CMD_LUZ_OFF   4

// Audios
#define AUDIO_AGUA_100    1
#define AUDIO_AGUA_50     2
#define AUDIO_VACIO       3
#define AUDIO_CALENTANDO  4
#define AUDIO_TIBIA_LISTA 5

// Pines
const int FLOT_ALTO  = 3;
const int FLOT_MEDIO = 4;
const int FLOT_BAJO  = 5;
const int LED_REGADERA   = 6;
const int LED_CALENTADOR = 7;
const int LED_LUZ        = 8;

// Tiempos
const unsigned long TIEMPO_ESTABLE       = 1000;  // lectura estable del flotador
const unsigned long TIEMPO_CALENTAMIENTO = 8000;  // simulado
const unsigned long PERIODO_LCD          = 500;

// Flotador con filtro anti-rebote
struct Flotador {
  uint8_t pin;
  bool conAgua;
  bool candidato;
  unsigned long cambio;
};

Flotador fAlto  = {FLOT_ALTO,  false, false, 0};
Flotador fMedio = {FLOT_MEDIO, false, false, 0};
Flotador fBajo  = {FLOT_BAJO,  false, false, 0};

bool bombaOn = false;
bool calentando = false;
bool aviso50Dado = false;
unsigned long inicioCalentamiento = 0;
unsigned long ultimoLCD = 0;
const char* estado = "Sistema listo";

uint8_t registros[] = {0, 1, 2, 3, 4};
uint8_t buf[64];

void leerFlotador(Flotador &f) {
  bool lectura = (digitalRead(f.pin) == LOW);   // LOW = con agua
  if (lectura != f.candidato) {
    f.candidato = lectura;
    f.cambio = millis();
  }
  if (f.candidato != f.conAgua && millis() - f.cambio >= TIEMPO_ESTABLE) {
    f.conAgua = f.candidato;
  }
}

void iniciarFlotador(Flotador &f) {
  pinMode(f.pin, INPUT_PULLUP);
  f.conAgua = (digitalRead(f.pin) == LOW);
  f.candidato = f.conAgua;
}

const char* textoNivel() {
  if (!fBajo.conAgua)  return "VACIO";
  if (!fMedio.conAgua) return "BAJO";
  if (!fAlto.conAgua)  return "50%";
  return "100%";
}

void lcdLinea(uint8_t fila, const char* texto) {
  char linea[17];
  snprintf(linea, sizeof(linea), "%-16s", texto);
  lcd.setCursor(0, fila);
  lcd.print(linea);
}

void bombaOff() {
  bombaOn = false;
  digitalWrite(LED_REGADERA, LOW);
}

void calentadorOff() {
  calentando = false;
  digitalWrite(LED_CALENTADOR, LOW);
}

void iniciarBomba() {
  bombaOn = true;
  digitalWrite(LED_REGADERA, HIGH);
  estado = "Regadera ON";

  if (fAlto.conAgua) {
    player.play(AUDIO_AGUA_100);
    aviso50Dado = false;
  } else if (fMedio.conAgua) {
    player.play(AUDIO_AGUA_50);
    aviso50Dado = true;
  } else {
    aviso50Dado = true;   // nivel bajo: sin audio propio por ahora
  }
}

void setup() {
  Serial.begin(9600);

  pinMode(LED_REGADERA, OUTPUT);
  pinMode(LED_CALENTADOR, OUTPUT);
  pinMode(LED_LUZ, OUTPUT);
  digitalWrite(LED_REGADERA, LOW);
  digitalWrite(LED_CALENTADOR, LOW);
  digitalWrite(LED_LUZ, LOW);

  iniciarFlotador(fAlto);
  iniciarFlotador(fMedio);
  iniciarFlotador(fBajo);

  lcd.init();
  lcd.backlight();
  lcdLinea(0, "Iniciando...");

  delay(2000);                      // el MP3 lee la microSD
  dfSerial.begin(9600);
  player.begin(dfSerial, false);
  delay(1000);
  player.volume(20);

  myVR.begin(9600);
  myVR.listen();

  if (myVR.clear() == 0) Serial.println("Modulo de voz listo");
  else Serial.println("Error: modulo de voz no responde");

  if (myVR.load(registros, 5) >= 0) Serial.println("Comandos cargados");
  else Serial.println("Error al cargar comandos");
}

void loop() {
  // 1. Leer flotadores
  leerFlotador(fAlto);
  leerFlotador(fMedio);
  leerFlotador(fBajo);

  // 2. Comandos de voz
  int ret = myVR.recognize(buf, 50);
  if (ret > 0) {
    switch (buf[1]) {

      case CMD_INICIAR:
        Serial.println("INICIAR BANO");
        calentadorOff();
        if (!fBajo.conAgua) {
          Serial.println("  -> sin agua, no arranca");
          bombaOff();
          estado = "SIN AGUA";
          player.play(AUDIO_VACIO);
        } else {
          iniciarBomba();
        }
        break;

      case CMD_TERMINAR:
        Serial.println("TERMINAR BANO");
        bombaOff();
        calentadorOff();
        estado = "Sistema listo";
        break;

      case CMD_TIBIA:
        Serial.println("AGUA TIBIA");
        bombaOff();
        if (!fBajo.conAgua) {
          Serial.println("  -> sin agua, no calienta");
          calentadorOff();
          estado = "SIN AGUA";
          player.play(AUDIO_VACIO);
        } else {
          calentando = true;
          inicioCalentamiento = millis();
          digitalWrite(LED_CALENTADOR, HIGH);
          estado = "Calentando...";
          player.play(AUDIO_CALENTANDO);
        }
        break;

      case CMD_LUZ_ON:
        Serial.println("PRENDE LUZ");
        digitalWrite(LED_LUZ, HIGH);
        break;

      case CMD_LUZ_OFF:
        Serial.println("APAGA LUZ");
        digitalWrite(LED_LUZ, LOW);
        break;
    }
  }

  // 3. Protección: sin agua con bomba o calentador activos
  if ((bombaOn || calentando) && !fBajo.conAgua) {
    Serial.println("PROTECCION: sin agua -> bomba y calentador OFF");
    bombaOff();
    calentadorOff();
    estado = "SIN AGUA";
    player.play(AUDIO_VACIO);
  }

  // 4. Aviso de 50% (una sola vez)
  if (bombaOn && !aviso50Dado && fMedio.conAgua && !fAlto.conAgua) {
    Serial.println("Aviso: recipiente al 50%");
    player.play(AUDIO_AGUA_50);
    aviso50Dado = true;
  }

  // 5. Fin del calentamiento simulado
  if (calentando && (millis() - inicioCalentamiento >= TIEMPO_CALENTAMIENTO)) {
    Serial.println("Temperatura alcanzada -> calentador OFF, bomba ON");
    calentadorOff();
    player.play(AUDIO_TIBIA_LISTA);
    bombaOn = true;
    digitalWrite(LED_REGADERA, HIGH);
    aviso50Dado = !fAlto.conAgua;
    estado = "Regadera ON";
  }

  // 6. Actualizar LCD
  if (millis() - ultimoLCD >= PERIODO_LCD) {
    ultimoLCD = millis();
    char linea2[17];
    snprintf(linea2, sizeof(linea2), "Nivel: %s", textoNivel());
    lcdLinea(0, estado);
    lcdLinea(1, linea2);
  }
}
