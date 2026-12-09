
const int flotador = 2;

void setup() {
  Serial.begin(9600);

  pinMode(flotador, INPUT_PULLUP);
}

void loop() {

  int estado = digitalRead(flotador);

  if (estado == LOW) {
    Serial.println("Flotador: ARRIBA Y CON AGUA");
  } 
  else {
    Serial.println("Flotador: ABAJO Y SIN AGUA");
  }

  delay(500);
}
