
const int leds[10] = {2, 3, 4, 5, 6, 7, 8, 9, 10, 11};

const int S0 = 12;
const int S1 = 13;

int secuenciaAnterior = -1;

unsigned long tiempoAnterior = 0;
const int intervalo = 400;

int paso = 0;

void setup() {
  for (int i = 0; i < 10; i++) {
    pinMode(leds[i], OUTPUT);
  }

  pinMode(S0, INPUT_PULLUP);
  pinMode(S1, INPUT_PULLUP);
}

void apagarLeds() {
  for (int i = 0; i < 10; i++) {
    digitalWrite(leds[i], LOW);
  }
}

void mostrarBinario(int numero) {
  for (int i = 0; i < 10; i++) {
    digitalWrite(leds[i], bitRead(numero, i));
  }
}

void loop() {

  // Leer los dos jumpers
  int bit0 = digitalRead(S0);
  int bit1 = digitalRead(S1);

  // Convertir a número de 0 a 3
  int seleccion = (!bit1 * 2) + !bit0;

  // Reiniciar secuencia si cambia el jumper
  if (seleccion != secuenciaAnterior) {
    secuenciaAnterior = seleccion;
    paso = 0;
    tiempoAnterior = 0;
    apagarLeds();
  }

  // 00: Todo apagado
  if (seleccion == 0) {
    apagarLeds();
  }

  // 01: Centro hacia afuera
  else if (seleccion == 1) {
    if (millis() - tiempoAnterior >= intervalo) {
      tiempoAnterior = millis();

      apagarLeds();

      for (int i = 0; i < 10; i++) {
        if (i >= 4 - paso && i <= 5 + paso) {
          digitalWrite(leds[i], HIGH);
        }
      }

      paso++;
      if (paso > 4) paso = 0;
    }
  }

  // 10: Izquierda a derecha, de dos en dos
  else if (seleccion == 2) {
    if (millis() - tiempoAnterior >= intervalo) {
      tiempoAnterior = millis();

      apagarLeds();

      for (int i = 0; i < paso * 2 && i < 10; i++) {
        digitalWrite(leds[i], HIGH);
      }

      paso++;
      if (paso > 5) paso = 0;
    }
  }

  // 11: Conteo binario
  else if (seleccion == 3) {
    if (millis() - tiempoAnterior >= intervalo) {
      tiempoAnterior = millis();

      mostrarBinario(paso);

      paso++;
      if (paso > 1023) paso = 0;
    }
  }
}

