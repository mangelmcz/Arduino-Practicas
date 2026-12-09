int pin_foco = 2;

void setup() {
  pinMode(pin_foco, OUTPUT);
}

void loop() {
  digitalWrite(pin_foco, HIGH);  // Encender el foco
  delay(2000);

  digitalWrite(pin_foco, LOW);   // Apagar el foco
  delay(2000);
}