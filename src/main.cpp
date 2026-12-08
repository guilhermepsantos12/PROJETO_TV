// ============================================================================
// MEDIDOR DE DECIBÉIS (dB) EM 3 NÍVEIS - MAX9814 + ESP32-S3
// - Até 85 dB: LED RGB apagado
// - Acima de 85 dB: LED RGB em AZUL VIBRANTE
// - Acima de 100 dB: LED RGB em VERMELHO + BUZZER apita + [AVISO: MUITO BARULHO!]
// - Controla o brilho proporcional de um LED externo
// ============================================================================

#include <Arduino.h>
#include <math.h>

const int PINO_MIC    = 4;  // OUT do MAX9814 no pino 4
const int PINO_LED    = 19; // LED externo no pino 19
const int PINO_BUZZER = 18; // I/O do Buzzer Passivo no pino 18

#ifndef RGB_BUILTIN
  #define RGB_BUILTIN 48
#endif

unsigned long ultimoPrint = 0;
const unsigned long INTERVALO_SERIAL = 500;
bool buzzerAtivo = false;

// Limites de disparo
const float LIMITE_AZUL     = 85.0;  // Acima de 85 dB: LED Azul
const float LIMITE_VERMELHO = 100.0; // Acima de 100 dB: LED Vermelho + Buzzer + Aviso

void setup() {
  Serial.begin(115200);
  pinMode(PINO_LED, OUTPUT);
  
  ledcAttach(PINO_BUZZER, 2700, 8);
  ledcWriteTone(PINO_BUZZER, 0);

  rgbLedWrite(RGB_BUILTIN, 0, 0, 0);
}

void loop() {
  unsigned long inicio = millis();
  long soma = 0;
  int amostras = 0;
  int leituras[500];

  while (millis() - inicio < 50 && amostras < 500) {
    int val = analogRead(PINO_MIC);
    leituras[amostras] = val;
    soma += val;
    amostras++;
  }

  float media = (float)soma / amostras;

  double somaQuadrados = 0;
  for (int i = 0; i < amostras; i++) {
    double diff = leituras[i] - media;
    somaQuadrados += diff * diff;
  }
  float rms = sqrt(somaQuadrados / amostras);
  if (rms < 1.0) rms = 1.0;

  float decibeis = 20.0 * log10(rms) + 42.0;
  decibeis = constrain(decibeis, 30.0, 115.0);

  // Exibição no Monitor Serial a cada 0,5 segundo
  if (millis() - ultimoPrint >= INTERVALO_SERIAL) {
    ultimoPrint = millis();

    int tamanhoOnda = map((int)decibeis, 30, 115, 0, 25);
    tamanhoOnda = constrain(tamanhoOnda, 0, 25);

    Serial.print("RMS: ");
    Serial.print(rms, 0);
    Serial.print("\t| Decibeis: ");
    Serial.print(decibeis, 1);
    Serial.print(" dB | [");

    for (int i = 0; i < 25; i++) {
      if (i < tamanhoOnda) Serial.print("#");
      else Serial.print("-");
    }
    Serial.print("]");

    if (decibeis > LIMITE_VERMELHO) {
      Serial.println(" [AVISO: MUITO BARULHO!]");
    } else if (decibeis > LIMITE_AZUL) {
      Serial.println(" [SOM ALTO]");
    } else {
      Serial.println();
    }
  }

  // CONTROLE DO LED RGB DA PLACA E DO BUZZER POR NÍVEL DE DECIBÉIS
  if (decibeis > LIMITE_VERMELHO) {
    // Nível Crítico (> 100 dB): LED Vermelho + Buzzer ligado
    rgbLedWrite(RGB_BUILTIN, 255, 0, 0); // Vermelho intenso
    if (!buzzerAtivo) {
      ledcWriteTone(PINO_BUZZER, 2700);
      buzzerAtivo = true;
    }
  } 
  else if (decibeis > LIMITE_AZUL) {
    // Nível Médio (85 dB a 100 dB): LED Azul Vibrante + Buzzer desligado
    rgbLedWrite(RGB_BUILTIN, 0, 80, 255); // Azul vibrante
    if (buzzerAtivo) {
      ledcWriteTone(PINO_BUZZER, 0);
      buzzerAtivo = false;
    }
  } 
  else {
    // Nível Normal (<= 85 dB): LED apagado + Buzzer desligado
    rgbLedWrite(RGB_BUILTIN, 0, 0, 0);
    if (buzzerAtivo) {
      ledcWriteTone(PINO_BUZZER, 0);
      buzzerAtivo = false;
    }
  }

  // Controle proporcional de brilho no LED externo da protoboard
  int brilho = map((int)decibeis, 40, 115, 0, 255);
  brilho = constrain(brilho, 0, 255);
  analogWrite(PINO_LED, brilho);
}
