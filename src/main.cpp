#include <Arduino.h>
#include <math.h>
#include <LiquidCrystal_I2C.h>
#include <WiFi.h>       
#include <ESPmDNS.h>    
#include <WiFiUdp.h>    
#include <ArduinoOTA.h> 

// Configurações do WiFi e OTA
const char* WIFI_SSID = "SENAI EDUCACIONAL"; 
const char* WIFI_PASS = "info@134";     
const char* NOME_OTA  = "sensorRuido-esp32";   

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
void configurarOTA();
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

  configurarOTA();
}

void loop() {
  ArduinoOTA.handle();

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



void configurarOTA() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Conectando Wi-Fi...");

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  Serial.printf("[OTA] Conectando a rede '%s'", WIFI_SSID);

  // Aguarda a conexão (tenta por até 10 segundos para não travar)
  unsigned long tempoInicio = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - tempoInicio < 10000) {
    delay(250);
    Serial.printf(".");
  }

  // Se não conectar ao Wi-Fi, avisa no LCD e segue funcionando offline
  if (WiFi.status() != WL_CONNECTED) {
    Serial.printf("\n[OTA] Falha no Wi-Fi. Rodando em modo offline.\n");
    lcd.setCursor(0, 1);
    lcd.print("Falha no Wi-Fi!");
    delay(1500);
    lcd.clear();
    return;
  }

  // Mostra o IP obtido no Serial (usando printf) e no LCD
  Serial.printf("\n[OTA] Wi-Fi conectado! IP: %s\n", WiFi.localIP().toString().c_str());
  
  lcd.setCursor(0, 1);
  lcd.print("IP: ");
  lcd.print(WiFi.localIP());

  // Define o nome do dispositivo na rede
  ArduinoOTA.setHostname(NOME_OTA);

  // (Opcional) A linha abaixo configura uma senha para a atualização OTA. Se não quiser senha, comente ou remova esta linha.
  ArduinoOTA.setPassword("tv123");


  ArduinoOTA.onStart([]() {
    ledcWriteTone(PINO_BUZZER, 0);
    rgbLedWrite(RGB_BUILTIN, 0, 255, 0); // LED Verde indica início da atualização
    
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("ATUALIZANDO OTA...");
    Serial.printf("\n[OTA] Iniciando atualizacao do firmware...\n");
  });

  ArduinoOTA.onEnd([]() {
    rgbLedWrite(RGB_BUILTIN, 0, 0, 0);
    lcd.setCursor(0, 2);
    lcd.print("Concluido! Reinic.");
    Serial.printf("\n[OTA] Atualizacao concluida com sucesso! Reiniciando...\n");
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
    rgbLedWrite(RGB_BUILTIN, 255, 0, 0); // LED Vermelho em caso de erro
    lcd.setCursor(0, 2);
    lcd.print("Erro no OTA: ");
    lcd.print(error);
    Serial.printf("\n[OTA] Erro[%u] durante a transferencia.\n", error);
  });

  // Inicia o serviço OTA efetivamente
  ArduinoOTA.begin();
  Serial.printf("[OTA] Pronto! Hostname: %s.local\n", NOME_OTA);
  
  delay(2000); // Pausa breve para ler o IP no display LCD
  lcd.clear();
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

  // Monta a barra visual em uma string C antes de imprimir
  char barraOnda[26];
  for (int i = 0; i < 25; i++) {
    barraOnda[i] = (i < tamanhoOndaSerial) ? '#' : '-';
  }
  barraOnda[25] = '\0';

  const char* status = "";
  if (decibeis > LIMITE_VERMELHO) {
    status = " [AVISO: MUITO BARULHO!]";
  } else if (decibeis > LIMITE_AZUL) {
    status = " [SOM ALTO]";
  }

  Serial.printf("RMS: %.0f\t| Decibeis: %.1f dB | [%s]%s\n", rms, decibeis, barraOnda, status);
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
    rgbLedWrite(RGB_BUILTIN, 255, 0, 0);    //! Vermelho intenso (maior que 100 dB)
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
