
#include <OneWire.h>
#include <DallasTemperature.h>

#define SENSOR 2
#define RELAY 3

OneWire oneWire(SENSOR);
DallasTemperature sensor(&oneWire);

void setup() {

  Serial.begin(9600);

  pinMode(RELAY, OUTPUT);

  // Relay Low Trigger: apagado
  digitalWrite(RELAY, HIGH);

  sensor.begin();
}

void loop() {

  sensor.requestTemperatures();

  float temperatura = sensor.getTempCByIndex(0);

  if (temperatura == DEVICE_DISCONNECTED_C) {

    digitalWrite(RELAY, HIGH);
    Serial.println("Error en el sensor");

  } 
  else {

    Serial.print("Temperatura: ");
    Serial.print(temperatura);
    Serial.println(" C");

    if (temperatura < 24.0) {

      digitalWrite(RELAY, LOW);
      Serial.println("Calentador ENCENDIDO");

    } 
    else {

      digitalWrite(RELAY, HIGH);
      Serial.println("Calentador APAGADO");

    }
  }

  Serial.println("----------------");

  delay(1000);
}
