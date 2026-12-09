
#include <OneWire.h>
#include <DallasTemperature.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// Pin de datos del DS18B20
#define PIN_SENSOR 2

// Configuracion del sensor
OneWire oneWire(PIN_SENSOR);
DallasTemperature sensor(&oneWire);

// Configuracion de la pantalla LCD
LiquidCrystal_I2C lcd(0x27, 16, 2);

void setup() {

  Serial.begin(9600);

  // Inicializar sensor
  sensor.begin();

  // Inicializar pantalla
  lcd.init();
  lcd.backlight();

  // Mensaje inicial
  lcd.setCursor(0, 0);
  lcd.print("Sistema iniciado");

  lcd.setCursor(0, 1);
  lcd.print("DS18B20 + LCD");

  delay(2000);
  lcd.clear();
}

void loop() {

  // Solicitar temperatura
  sensor.requestTemperatures();

  // Obtener temperatura en Celsius
  float temperatura = sensor.getTempCByIndex(0);

  // Mostrar titulo
  lcd.setCursor(0, 0);
  lcd.print("Temperatura:");

  // Verificar si el sensor responde
  if (temperatura == DEVICE_DISCONNECTED_C) {

    lcd.setCursor(0, 1);
    lcd.print("Error sensor   ");

    Serial.println("Error: sensor desconectado");

  } 
  else {

    // Mostrar temperatura en LCD
    lcd.setCursor(0, 1);
    lcd.print(temperatura, 2);
    lcd.print((char)223);
    lcd.print("C          ");

    // Mostrar temperatura en monitor serie
    Serial.print("Temperatura: ");
    Serial.print(temperatura);
    Serial.println(" C");

  }

  delay(1000);
}
