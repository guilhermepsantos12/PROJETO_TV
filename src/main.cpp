#include <Arduino.h>
#include <math.h>
#include <LiquidCrystal_I2C.h>

// --- Pinagem do Sensor, LED e Buzzer ---
const int PINO_MIC    = 4;
const int PINO_BUZZER = 18;

LiquidCrystal_I2C lcd(0x27, 20, 4);

#ifndef RGB_BUILTIN
  #define RGB_BUILTIN 48
#endif

unsigned long ultimoPrint = 0;
const unsigned long INTERVALO_ATUALIZACAO = 500;
bool buzzerAtivo = false;

// Limites de disparo
const float LIMITE_AZUL     = 85.0;  //* Acima de 85 dB: LED Azul
const float LIMITE_VERMELHO = 100.0; //* Acima de 100 dB: LED Vermelho + Buzzer + Aviso

// --- Protótipos das Funções ---
void iniciarDisplay();
float calcularRMS();
float calcularDecibeis(float rms);
void exibirSerial(float rms, float decibeis);
void exibirLCD(float rms, float decibeis);
void controlarAlertas(float decibeis);

void setup() {
  Serial.begin(115200);

  ledcAttach(PINO_BUZZER, 2700, 8);
  ledcWriteTone(PINO_BUZZER, 0);
  rgbLedWrite(RGB_BUILTIN, 0, 0, 0);

  iniciarDisplay();
}

void loop() {
  float rms = calcularRMS();
  float decibeis = calcularDecibeis(rms);

  //* Atualiza Serial e Display LCD 20x4 a cada 0,5 segundo
  if (millis() - ultimoPrint >= INTERVALO_ATUALIZACAO) {
    ultimoPrint = millis();
    exibirSerial(rms, decibeis);
    exibirLCD(rms, decibeis);
  }

  controlarAlertas(decibeis);
}


void iniciarDisplay() {
  lcd.init();
  lcd.backlight();

  lcd.setCursor(0, 0);
  lcd.print("   DECIBELIMETRO    ");
  lcd.setCursor(0, 1);
  lcd.print("   Iniciando...     ");

  delay(1000);
  lcd.clear();
}

//* Calcula o RMS (intensidade real do som) a partir da variação das leituras do microfone (MAX9814)
float calcularRMS() {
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

  return rms;
}

float calcularDecibeis(float rms) {
  float decibeis = 20.0 * log10(rms) + 42.0;
  return constrain(decibeis, 30.0, 115.0);
}

void exibirSerial(float rms, float decibeis) {
  int tamanhoOndaSerial = map((int)decibeis, 30, 115, 0, 25);
  tamanhoOndaSerial = constrain(tamanhoOndaSerial, 0, 25);

  Serial.print("RMS: ");
  Serial.print(rms, 0);
  Serial.print("\t| Decibeis: ");
  Serial.print(decibeis, 1);
  Serial.print(" dB | [");
  for (int i = 0; i < 25; i++) {
    if (i < tamanhoOndaSerial) Serial.print("#");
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

void exibirLCD(float rms, float decibeis) {
  //* Linha 0: Valor do RMS
  lcd.setCursor(0, 0);
  lcd.print("RMS: ");
  lcd.print(rms, 0);
  lcd.print("          ");

  //* Linha 1: Valor dos Decibéis
  lcd.setCursor(0, 1);
  lcd.print("Decibeis: ");
  lcd.print(decibeis, 1);
  lcd.print(" dB   ");

  //* Linha 2: Onda visual completa
  int tamanhoOndaLCD = map((int)decibeis, 30, 115, 0, 18);
  tamanhoOndaLCD = constrain(tamanhoOndaLCD, 0, 18);

  lcd.setCursor(0, 2);
  lcd.print("[");
  for (int i = 0; i < 18; i++) {
    if (i < tamanhoOndaLCD) {
      lcd.print("#");
    } else {
      lcd.print("-");
    }
  }
  lcd.print("]");

  //* Linha 3: Status / Aviso de Barulho
  lcd.setCursor(0, 3);
  if (decibeis > LIMITE_VERMELHO) {
    lcd.print("AVISO:MUITO BARULHO!");
  } else if (decibeis > LIMITE_AZUL) {
    lcd.print("STATUS: SOM ALTO    ");
  } else {
    lcd.print("STATUS: NORMAL      ");
  }
}

void controlarAlertas(float decibeis) {
  if (decibeis > LIMITE_VERMELHO) {
    rgbLedWrite(RGB_BUILTIN, 255, 0, 0);    //! Vermelho intenso (> 100 dB)
    if (!buzzerAtivo) {
      ledcWriteTone(PINO_BUZZER, 2700);
      buzzerAtivo = true;
    }
  } else if (decibeis > LIMITE_AZUL) {
    rgbLedWrite(RGB_BUILTIN, 0, 80, 255);   //? Azul vibrante (85 a 100 dB)
    if (buzzerAtivo) {
      ledcWriteTone(PINO_BUZZER, 0);
      buzzerAtivo = false;
    }
  } else {
    rgbLedWrite(RGB_BUILTIN, 0, 0, 0);      // Apagado (<= 85 dB)
    if (buzzerAtivo) {
      ledcWriteTone(PINO_BUZZER, 0);
      buzzerAtivo = false;
    }
  }
}

