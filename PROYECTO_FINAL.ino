#include <SoftwareSerial.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include "VoiceRecognitionV3.h"
#include "DFRobotDFPlayerMini.h"

VR myVR(10, 11);
SoftwareSerial dfSerial(12, 13);
DFRobotDFPlayerMini player;
LiquidCrystal_I2C lcd(0x27, 16, 2);
OneWire oneWire(2);
DallasTemperature sensor(&oneWire);

// Comandos de voz (registros)
#define CMD_COMENZAR  0
#define CMD_DETENER  1
#define CMD_TIBIA     2
#define CMD_LUZ_ON    3
#define CMD_LUZ_OFF   4

// Audios
#define AUDIO_AGUA_100    1
#define AUDIO_AGUA_50     2
#define AUDIO_VACIO       3
#define AUDIO_CALENTANDO  4
#define AUDIO_TIBIA_LISTA 5

// Relays: lógica invertida (LOW = encendido)
#define RELE_ON  LOW
#define RELE_OFF HIGH

const int FLOT_ALTO  = 3;
const int FLOT_MEDIO = 4;
const int FLOT_BAJO  = 5;
const int RELE_BOMBA      = 6;
const int RELE_CALENTADOR = 7;
const int RELE_LUZ        = 8;

// Temperaturas (°C)
const float TEMP_OBJETIVO   = 30.0;   // nominal 37.0, 30.0 para la demostración
const float TEMP_REARRANQUE = 28.0;   // nominal 35.0
const float TEMP_MAX        = 42.0;

// Tiempos (ms)
const unsigned long TIEMPO_ESTABLE    = 1000;
const unsigned long PERIODO_TEMP      = 1000;
const unsigned long PERIODO_LCD       = 500;
const unsigned long TIEMPO_MAX_CALENT = 20UL * 60UL * 1000UL;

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
bool calentadorActivo = false;
bool esperandoTemp = false;   // calentando antes de abrir el agua
bool modoTibia = false;       // manteniendo temperatura con la bomba encendida
bool aviso50Dado = false;

float tempActual = 0;
bool tempValida = false;
uint8_t fallosTemp = 0;

unsigned long ultimaTemp = 0;
unsigned long ultimoLCD = 0;
unsigned long inicioCalentamiento = 0;
const char* estado = "Sistema listo";

uint8_t registros[] = {0, 1, 2, 3, 4};
uint8_t buf[64];

void iniciarFlotador(Flotador &f) {
  pinMode(f.pin, INPUT_PULLUP);
  f.conAgua = (digitalRead(f.pin) == LOW);
  f.candidato = f.conAgua;
}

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

void calentadorOn()  { calentadorActivo = true;  digitalWrite(RELE_CALENTADOR, RELE_ON); }
void calentadorOff() { calentadorActivo = false; digitalWrite(RELE_CALENTADOR, RELE_OFF); }
void bombaOff()      { bombaOn = false;          digitalWrite(RELE_BOMBA, RELE_OFF); }

void apagarTodo() {
  bombaOff();
  calentadorOff();
  esperandoTemp = false;
  modoTibia = false;
}

void arrancarBomba(bool anunciarNivel) {
  bombaOn = true;
  digitalWrite(RELE_BOMBA, RELE_ON);
  estado = "Regadera ON";

  if (anunciarNivel) {
    if (fAlto.conAgua) {
      player.play(AUDIO_AGUA_100);
      aviso50Dado = false;
    } else if (fMedio.conAgua) {
      player.play(AUDIO_AGUA_50);
      aviso50Dado = true;
    } else {
      aviso50Dado = true;
    }
  } else {
    aviso50Dado = !fAlto.conAgua;
  }
}

void actualizarTemperatura() {
  if (millis() - ultimaTemp < PERIODO_TEMP) return;
  ultimaTemp = millis();

  float t = sensor.getTempCByIndex(0);   // resultado de la petición anterior
  sensor.requestTemperatures();          // pide la siguiente, sin esperar

  if (t == DEVICE_DISCONNECTED_C || t == 85.0) {
    if (fallosTemp < 255) fallosTemp++;
    if (fallosTemp >= 3) tempValida = false;
  } else {
    tempActual = t;
    tempValida = true;
    fallosTemp = 0;
  }
}

void setup() {
  Serial.begin(9600);

  // Relays: primero apagados, luego como salida
  digitalWrite(RELE_BOMBA, RELE_OFF);
  digitalWrite(RELE_CALENTADOR, RELE_OFF);
  digitalWrite(RELE_LUZ, RELE_OFF);
  pinMode(RELE_BOMBA, OUTPUT);
  pinMode(RELE_CALENTADOR, OUTPUT);
  pinMode(RELE_LUZ, OUTPUT);

  iniciarFlotador(fAlto);
  iniciarFlotador(fMedio);
  iniciarFlotador(fBajo);

  lcd.init();
  lcd.backlight();
  lcdLinea(0, "Iniciando...");

  sensor.begin();
  sensor.setWaitForConversion(false);
  sensor.requestTemperatures();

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
  // 1. Sensores
  leerFlotador(fAlto);
  leerFlotador(fMedio);
  leerFlotador(fBajo);
  actualizarTemperatura();

  // 2. Comandos de voz
  int ret = myVR.recognize(buf, 50);
  if (ret > 0) {
    switch (buf[1]) {

      case CMD_COMENZAR:
        Serial.println("COMENZAR BANO");
        apagarTodo();
        if (!fBajo.conAgua) {
          estado = "SIN AGUA";
          player.play(AUDIO_VACIO);
        } else if (tempValida && tempActual >= TEMP_MAX) {
          estado = "Agua muy caliente";
        } else {
          arrancarBomba(true);
        }
        break;

      case CMD_DETENER:
        Serial.println("DETENER BANO");
        apagarTodo();
        estado = "Sistema listo";
        break;

      case CMD_TIBIA:
        Serial.println("AGUA TIBIA");
        apagarTodo();
        if (!fBajo.conAgua) {
          estado = "SIN AGUA";
          player.play(AUDIO_VACIO);
        } else if (!tempValida) {
          estado = "Error sensor";
        } else if (tempActual >= TEMP_MAX) {
          estado = "Agua muy caliente";
        } else if (tempActual >= TEMP_OBJETIVO) {
          modoTibia = true;
          player.play(AUDIO_TIBIA_LISTA);
          arrancarBomba(false);
        } else {
          esperandoTemp = true;
          inicioCalentamiento = millis();
          calentadorOn();
          estado = "Calentando...";
          player.play(AUDIO_CALENTANDO);
        }
        break;

      case CMD_LUZ_ON:
        Serial.println("PRENDE LUZ");
        digitalWrite(RELE_LUZ, RELE_ON);
        break;

      case CMD_LUZ_OFF:
        Serial.println("APAGA LUZ");
        digitalWrite(RELE_LUZ, RELE_OFF);
        break;
    }
  }

  // 3. Protección: sin agua
  if ((bombaOn || calentadorActivo || esperandoTemp) && !fBajo.conAgua) {
    Serial.println("PROTECCION: sin agua");
    apagarTodo();
    estado = "SIN AGUA";
    player.play(AUDIO_VACIO);
  }

  // 4. Protección: sensor con falla mientras se calienta
  if ((calentadorActivo || esperandoTemp) && !tempValida) {
    Serial.println("PROTECCION: error de sensor");
    apagarTodo();
    estado = "Error sensor";
  }

  // 5. Protección: temperatura máxima
  if (tempValida && tempActual >= TEMP_MAX && (calentadorActivo || esperandoTemp || modoTibia)) {
    Serial.println("PROTECCION: temperatura maxima");
    apagarTodo();
    estado = "Temp. maxima";
  }

  // 6. Protección: calentamiento demasiado largo
  if (esperandoTemp && millis() - inicioCalentamiento >= TIEMPO_MAX_CALENT) {
    Serial.println("PROTECCION: tiempo de calentamiento excedido");
    apagarTodo();
    estado = "Error calentador";
  }

  // 7. Llegó a la temperatura objetivo
  if (esperandoTemp && tempValida && tempActual >= TEMP_OBJETIVO) {
    Serial.println("Temperatura alcanzada");
    esperandoTemp = false;
    calentadorOff();
    modoTibia = true;
    player.play(AUDIO_TIBIA_LISTA);
    arrancarBomba(false);
  }

  // 8. Mantener temperatura con la bomba encendida (histéresis)
  if (modoTibia && bombaOn && tempValida) {
    if (!calentadorActivo && tempActual <= TEMP_REARRANQUE) calentadorOn();
    if (calentadorActivo && tempActual >= TEMP_OBJETIVO)    calentadorOff();
  }

  // 9. Aviso de 50% (una sola vez)
  if (bombaOn && !aviso50Dado && fMedio.conAgua && !fAlto.conAgua) {
    Serial.println("Aviso: recipiente al 50%");
    player.play(AUDIO_AGUA_50);
    aviso50Dado = true;
  }

  // 10. LCD
  if (millis() - ultimoLCD >= PERIODO_LCD) {
    ultimoLCD = millis();
    char tbuf[8];
    char linea2[17];
    if (tempValida) dtostrf(tempActual, 4, 1, tbuf);
    else strcpy(tbuf, "--.-");
    snprintf(linea2, sizeof(linea2), "T:%sC N:%s", tbuf, textoNivel());
    lcdLinea(0, estado);
    lcdLinea(1, linea2);
  }
}