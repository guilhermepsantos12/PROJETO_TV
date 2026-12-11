#include <Arduino.h>
#include <math.h>
#include <LiquidCrystal_I2C.h>
#include <WiFi.h>
#include <esp_now.h>
#include <ESPmDNS.h>
#include <WiFiUdp.h>
#include <ArduinoOTA.h>

//* Endereço MAC do ESP32 debaixo da TV (D8:3B:DA:4C:FA:28)
uint8_t macBaseTV[] = {0xD8, 0x3B, 0xDA, 0x4C, 0xFA, 0x28};

//* Estrutura compactada (packed) para garantir bytes idênticos entre as duas placas
typedef struct __attribute__((packed)) struct_dados {
  float rms;
  float decibeis;
  uint8_t audioAtivo;
} struct_dados;

struct_dados dadosEnvio;
esp_now_peer_info_t peerInfo;

//* Config WiFi e OTA
const char *WIFI_SSID = "SENAI EDUCACIONAL";
const char *WIFI_PASS = "info@134";
const char *NOME_OTA  = "sensorRuido-esp32";

//* Pinagem
const int PINO_MIC    = 4;
const int PINO_BUZZER = 18;

LiquidCrystal_I2C lcd(0x27, 20, 4);

#ifndef RGB_BUILTIN
  #define RGB_BUILTIN 48
#endif

unsigned long ultimoPrint = 0;
const unsigned long INTERVALO_ATUALIZACAO = 500;

bool buzzerAtivo = false;

//* Limites de disparo
const float LIMITE_AZUL     = 85.0;
const float LIMITE_VERMELHO = 100.0;

//* Detecta atividade sonora
bool audioAtivo = false;
const float LIMITE_RMS_AUDIO = 8.0;
unsigned long ultimoAudio = 0;
const unsigned long TEMPO_SEM_AUDIO = 5000;

//* Prototipos das funcoes
void configurarOTA();
void configurarESPNOW();
void iniciarDisplay();
float calcularRMS();
float calcularDecibeis(float rms);
void detectarAtividadeAudio(float rms);
void exibirSerial(float rms, float decibeis);
void exibirLCD(float rms, float decibeis);
void controlarAlertas(float decibeis);

void setup()
{
  Serial.begin(115200);

  ledcAttach(PINO_BUZZER, 2700, 8);
  ledcWriteTone(PINO_BUZZER, 0);

  rgbLedWrite(RGB_BUILTIN, 0, 0, 0);

  iniciarDisplay();
  configurarOTA();
  configurarESPNOW();
}

void loop()
{
  ArduinoOTA.handle();

  float rms = calcularRMS();
  float decibeis = calcularDecibeis(rms);

  detectarAtividadeAudio(rms);

  // Atualiza Serial, LCD e envia diretamente para o ESP32 da TV a cada 0,5 segundo
  if (millis() - ultimoPrint >= INTERVALO_ATUALIZACAO)
  {
    ultimoPrint = millis();

    exibirSerial(rms, decibeis);
    exibirLCD(rms, decibeis);

    dadosEnvio.rms = rms;
    dadosEnvio.decibeis = decibeis;
    dadosEnvio.audioAtivo = audioAtivo ? 1 : 0;
    esp_now_send(macBaseTV, (uint8_t *) &dadosEnvio, sizeof(dadosEnvio));
  }

  controlarAlertas(decibeis);
}

void configurarOTA()
{
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Conectando Wi-Fi...");

  WiFi.mode(WIFI_AP_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  Serial.printf("Conectando a rede '%s'", WIFI_SSID);

  unsigned long tempoInicio = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - tempoInicio < 10000)
  {
    delay(250);
    Serial.printf(".");
  }

  if (WiFi.status() != WL_CONNECTED)
  {
    Serial.printf("\nFalha no Wi-Fi. Rodando em modo offline.\n");
    lcd.setCursor(0, 1);
    lcd.print("Falha no Wi-Fi!");
    delay(1500);
    lcd.clear();
    return;
  }

  Serial.printf("\nWi-Fi conectado! IP: %s\n", WiFi.localIP().toString().c_str());

  lcd.setCursor(0, 1);
  lcd.print("IP: ");
  lcd.print(WiFi.localIP());

  ArduinoOTA.setHostname(NOME_OTA);

  ArduinoOTA.onStart([]() {
    ledcWriteTone(PINO_BUZZER, 0);
    rgbLedWrite(RGB_BUILTIN, 0, 255, 0);
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("ATUALIZANDO OTA...");
    Serial.printf("\n[OTA] Iniciando atualizacao do firmware...\n");
  });

  ArduinoOTA.onEnd([]() {
    rgbLedWrite(RGB_BUILTIN, 0, 0, 0);
    lcd.setCursor(0, 2);
    lcd.print("Concluido! Reinic.");
    Serial.printf("\n[OTA] Atualizacao concluida com sucesso!\n");
  });

  ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
    unsigned int porcentagem = (progress / (total / 100));
    lcd.setCursor(0, 1);
    lcd.print("Progresso: ");
    lcd.print(porcentagem);
    lcd.print("%   ");
    Serial.printf("[OTA] Progresso: %u%%\r", porcentagem);
  });

  ArduinoOTA.onError([](ota_error_t error) {
    rgbLedWrite(RGB_BUILTIN, 255, 0, 0);
    lcd.setCursor(0, 2);
    lcd.print("Erro no OTA: ");
    lcd.print(error);
    Serial.printf("\n[OTA] Erro[%u] durante a transferencia.\n", error);
  });

  ArduinoOTA.begin();
  Serial.printf("[OTA] Pronto! Hostname: %s.local\n", NOME_OTA);

  delay(2000);
  lcd.clear();
}

void configurarESPNOW()
{
  if (esp_now_init() != ESP_OK)
  {
    Serial.println("[ESP-NOW] Erro ao iniciar!");
    return;
  }

  memcpy(peerInfo.peer_addr, macBaseTV, 6);
  peerInfo.channel = 0;
  peerInfo.encrypt = false;

  if (esp_now_add_peer(&peerInfo) == ESP_OK)
  {
    Serial.println("[ESP-NOW] Conectado diretamente ao ESP32 da TV!");
  }
  else
  {
    Serial.println("[ESP-NOW] Falha ao parear com ESP32 da TV.");
  }
}

void iniciarDisplay()
{
  lcd.init();
  lcd.backlight();

  lcd.setCursor(0, 0);
  lcd.print("   DECIBELIMETRO    ");
  lcd.setCursor(0, 1);
  lcd.print("   Iniciando...     ");

  delay(1000);
  lcd.clear();
}

float calcularRMS()
{
  unsigned long inicio = millis();
  long soma = 0;
  int amostrasMic = 0;
  int leituras[500];

  while (millis() - inicio < 50 && amostrasMic < 500)
  {
    int val = analogRead(PINO_MIC);
    leituras[amostrasMic] = val;
    soma += val;
    amostrasMic++;
  }

  float media = (float)soma / amostrasMic;

  double somaQuadrados = 0;
  for (int i = 0; i < amostrasMic; i++)
  {
    double diff = leituras[i] - media;
    somaQuadrados += diff * diff;
  }

  float rms = sqrt(somaQuadrados / amostrasMic);
  if (rms < 1.0)
  {
    rms = 1.0;
  }

  return rms;
}

float calcularDecibeis(float rms)
{
  float decibeis = 20.0 * log10(rms) + 42.0;
  return constrain(decibeis, 30.0, 115.0);
}

void detectarAtividadeAudio(float rms)
{
  if (rms > LIMITE_RMS_AUDIO)
  {
    ultimoAudio = millis();
    audioAtivo = true;
  }
  else if (millis() - ultimoAudio >= TEMPO_SEM_AUDIO)
  {
    audioAtivo = false;
  }
}

void exibirSerial(float rms, float decibeis)
{
  int tamanhoOndaSerial = map((int)decibeis, 30, 115, 0, 25);
  tamanhoOndaSerial = constrain(tamanhoOndaSerial, 0, 25);

  char barraOnda[26];
  for (int i = 0; i < 25; i++)
  {
    barraOnda[i] = (i < tamanhoOndaSerial) ? '#' : '-';
  }
  barraOnda[25] = '\0';

  const char *status = "";
  if (decibeis > LIMITE_VERMELHO)
  {
    status = " [AVISO: MUITO BARULHO!]";
  }
  else if (decibeis > LIMITE_AZUL)
  {
    status = " [SOM ALTO]";
  }

  Serial.printf("RMS: %.0f | Decibeis: %.1f dB | [%s]%s\n", rms, decibeis, barraOnda, status);
  Serial.printf("Atividade sonora: %s\n", audioAtivo ? "DETECTADA" : "NAO DETECTADA");
}

void exibirLCD(float rms, float decibeis)
{
  lcd.setCursor(0, 0);
  lcd.print("RMS: ");
  lcd.print(rms, 0);
  lcd.print(" AUD:");
  lcd.print(audioAtivo ? "SIM " : "NAO ");

  lcd.setCursor(0, 1);
  lcd.print("Decibeis: ");
  lcd.print(decibeis, 1);
  lcd.print(" dB   ");

  int tamanhoOndaLCD = map((int)decibeis, 30, 115, 0, 18);
  tamanhoOndaLCD = constrain(tamanhoOndaLCD, 0, 18);

  lcd.setCursor(0, 2);
  lcd.print("[");
  for (int i = 0; i < 18; i++)
  {
    lcd.print(i < tamanhoOndaLCD ? "#" : "-");
  }
  lcd.print("]");

  lcd.setCursor(0, 3);
  if (decibeis > LIMITE_VERMELHO)
  {
    lcd.print("AVISO:MUITO BARULHO!");
  }
  else if (decibeis > LIMITE_AZUL)
  {
    lcd.print("STATUS: SOM ALTO    ");
  }
  else
  {
    lcd.print("STATUS: NORMAL      ");
  }
}

void controlarAlertas(float decibeis)
{
  if (decibeis > LIMITE_VERMELHO)
  {
    rgbLedWrite(RGB_BUILTIN, 255, 0, 0);
    if (!buzzerAtivo)
    {
      ledcWriteTone(PINO_BUZZER, 2700);
      buzzerAtivo = true;
    }
  }
  else if (decibeis > LIMITE_AZUL)
  {
    rgbLedWrite(RGB_BUILTIN, 0, 80, 255);
    if (buzzerAtivo)
    {
      ledcWriteTone(PINO_BUZZER, 0);
      buzzerAtivo = false;
    }
  }
  else
  {
    rgbLedWrite(RGB_BUILTIN, 0, 0, 0);
    if (buzzerAtivo)
    {
      ledcWriteTone(PINO_BUZZER, 0);
      buzzerAtivo = false;
    }
  }
}
