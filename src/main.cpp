/**
 * @file 261209_TV_SALA
 * @brief Decibelimetro de sala de aula (ESP32-S3) com publicacao MQTT na AWS IoT Core.
 * @author Mariana de Oliveira Carneiro.
 * @date 2026-12-09
 * @version 1.1.0
 */

/** @brief Extensões */
#include <Arduino.h>
#include <ConectividadeESP32.h>
#include <WiFi.h>
#include <ArduinoOTA.h>
#include <LiquidCrystal_I2C.h>
#include <ArduinoJson.h>
#include <math.h>
#include <time.h>
#include <WebSocketsClient.h>
#include <Preferences.h>

/** @brief Configurações da Smart TV LG (WebOS) */
const char* TV_IP = "172.16.3.13"; // <-- Coloque aqui o IP da TV LG na rede da sala
const uint32_t INTERVALO_CHECK_TV_MS = 5000;

WebSocketsClient webSocketTV;
Preferences prefsTV;

String tvClientKey = "";
bool tvConectada = false;
bool tvWebSocketIniciado = false;
bool videoEmReproducao = false;
int volumeAtualTV = 20;

/** @brief Prototipagem */
/** @note Conectividade */
void aoSalvarPortal(const String &ssid);
void aoConectarWiFi();
void aoDesconectarWiFi();
void iniciarConexao();
void verificarBotao();
void aoConectarMQTT();
void aoDesconectarMQTT();
void aoReceberMensagemMQTT(const char *topico, const String &mensagem);
void confirmarRecebimentoMensagem(const char *id, bool ok, const String &texto);
time_t tempoAgora_posix();

/** @note Som, display e alertas */
void configurarOTA();
void iniciarDisplay();
float calcularRMS();
float calcularDecibeis(float rms);
void registrarAmostra(float rms, float decibeis);
const char *classificarRuido(float decibeis);
void exibirSerial(float rms, float decibeis);
void exibirLCD(float rms, float decibeis);
void controlarAlertas(float decibeis);
void enviarNivel();

/** @brief Configurações do portal */
#define NOME_PORTAL "tv-sala"
#define SENHA_PORTAL nullptr
const uint8_t QNT_FALHAS_ABRIR_PORTAL = 3;
const uint32_t TEMPO_PORTAL_SEG = 120;

/** @brief Configurações da AWS */
#define BROKER "afp9p6s0558q6-ats.iot.us-east-1.amazonaws.com"
#define PORTA_BROKER 8883
#define SALA_ID "sala-10"
#define CLIENT_ID "esp32-tvsala"
#define BASE_TOPICO_SALA "sala/10"
#define BASE_TOPICO_TV "tv/10"
#define CERT_CA "/certs/AmazonRootCA1.pem"
#define CERT_DISPOSITIVO "/certs/certificate.pem.crt"
#define CERT_CHAVE "/certs/private.pem.key"
const uint32_t INTERVALO_ENVIO_MS = 5000LU;

/** @brief Configurações do relógio */
#define FUSO_HORARIO "<-03>3"
#define SERVIDOR_NTP_1 "pool.ntp.org"
#define SERVIDOR_NTP_2 "time.google.com"
const time_t TS_MINIMO = 1767225600LL;

/** @brief Configurações do OTA */
#define NOME_OTA "sensor-esp32"
#define SENHA_OTA "12345"

/** @brief Diagnóstico de rede no boot (DNS + TCP 8883) */
#define TESTE_REDE_NO_BOOT 0

/** @brief Tópicos globais */
const char *TOPICO_PUB[] = {
    BASE_TOPICO_SALA "/pico",
    BASE_TOPICO_SALA "/nivel",
    BASE_TOPICO_SALA "/status",
    BASE_TOPICO_TV "/comando"};

const char *TOPICO_SUB[] = {
    BASE_TOPICO_SALA "/config",
    BASE_TOPICO_TV "/estado"};

enum IndicePub : uint8_t
{
  IDX_PUB_PICO = 0,
  IDX_PUB_NIVEL = 1,
  IDX_PUB_STATUS = 2,
  IDX_PUB_TV_COMANDO = 3
};

ConfigTopicos topicos = {TOPICO_PUB, 4, TOPICO_SUB, 2};

/** @brief Configurações do hardware */
const int PINO_BOOT = 0;
const int PINO_MIC = 4;
const int PINO_BUZZER = 18;
const uint32_t TEMPO_BOTAO_ABRIR_PORTAL_MS = 3000;

#ifndef RGB_BUILTIN
#define RGB_BUILTIN 48
#endif

LiquidCrystal_I2C lcd(0x27, 20, 4);

/** @brief Configurações do sensor de som */
const uint32_t INTERVALO_DISPLAY_MS = 500;
const uint32_t JANELA_AMOSTRAGEM_MS = 50;
const int MAX_AMOSTRAS = 500;
const float LIMITE_AZUL = 85.0;
const float LIMITE_VERMELHO = 100.0;

/** @brief Estado global */
bool otaIniciado = false;
float ultimoRms = 1.0f;
float ultimoDecibeis = 30.0f;

struct JanelaSom
{
  float soma;
  float pico;
  uint16_t amostras;
};
JanelaSom janela = {0.0f, 0.0f, 0};

void enviarToastTV(const String &mensagem) {
  if (!tvConectada) return;
  JsonDocument doc;
  doc["id"] = "toast_sala";
  doc["type"] = "request";
  doc["uri"] = "ssap://system.notifications/createToast";
  doc["payload"]["message"] = mensagem;

  String json;
  serializeJson(doc, json);
  webSocketTV.sendTXT(json);
}

void verificarVideoNaTV() {
  if (!tvConectada) return;
  webSocketTV.sendTXT("{\"id\":\"check_app\",\"type\":\"request\",\"uri\":\"ssap://com.webos.applicationManager/getForegroundAppInfo\"}");
}

void definirVolumeTV(int novoVolume) {
  if (!tvConectada) return;
  novoVolume = constrain(novoVolume, 0, 100);
  if (novoVolume == volumeAtualTV) return; // Evita enviar comando repetido

  JsonDocument doc;
  doc["id"] = "set_vol";
  doc["type"] = "request";
  doc["uri"] = "ssap://audio/setVolume";
  doc["payload"]["volume"] = novoVolume;

  String json;
  serializeJson(doc, json);
  webSocketTV.sendTXT(json);
  volumeAtualTV = novoVolume;
}

bool isAppVideo(const String &appId) {
  return (appId.indexOf("youtube") >= 0 ||
          appId.indexOf("netflix") >= 0 ||
          appId.indexOf("amazon") >= 0 ||
          appId.indexOf("disney") >= 0 ||
          appId.indexOf("browser") >= 0 ||
          appId.indexOf("hdmi") >= 0 ||
          appId.indexOf("mediaplayer") >= 0);
}

void eventoWebSocketTV(WStype_t type, uint8_t *payload, size_t length) {
  switch (type) {
    case WStype_DISCONNECTED:
      tvConectada = false;
      videoEmReproducao = false;
      Serial.println("[TV WebOS] Desconectada.");
      break;

    case WStype_CONNECTED: {
      Serial.println("[TV WebOS] Conectada! Enviando registro...");
      JsonDocument reg;
      reg["id"] = "reg_sala";
      reg["type"] = "register";
      if (tvClientKey.length() > 0) {
        reg["payload"]["client-key"] = tvClientKey;
      }
      String regStr;
      serializeJson(reg, regStr);
      webSocketTV.sendTXT(regStr);
      break;
    }

    case WStype_TEXT: {
      JsonDocument doc;
      if (deserializeJson(doc, payload, length)) return;

      const char *msgType = doc["type"] | "";
      const char *msgId   = doc["id"]   | "";

      // Pareamento inicial concluido (aceito na tela da TV)
      if (strcmp(msgType, "registered") == 0) {
        tvConectada = true;
        const char *novaChave = doc["payload"]["client-key"] | "";
        if (strlen(novaChave) > 0 && tvClientKey != String(novaChave)) {
          tvClientKey = String(novaChave);
          prefsTV.putString("client_key", tvClientKey);
          Serial.println("[TV WebOS] client-key salva na Flash!");
        }
        enviarToastTV("Sensor da Sala conectado a TV!");
        verificarVideoNaTV();
      }

      // Resposta de qual app esta aberto na TV
      if (strcmp(msgId, "check_app") == 0 && strcmp(msgType, "response") == 0) {
        String appId = doc["payload"]["appId"] | "";
        bool estavaReproduzindo = videoEmReproducao;
        videoEmReproducao = isAppVideo(appId);

        if (videoEmReproducao && !estavaReproduzindo) {
          Serial.println("[TV WebOS] Video em reproducao detectado: " + appId);
          enviarToastTV("Video em reproducao: ajuste automatico de audio ativo");
        }
      }
      break;
    }
  }
}

void setup()
{
  Serial.begin(115200);
  pinMode(PINO_BOOT, INPUT_PULLUP);

  ledcAttach(PINO_BUZZER, 2700, 8);
  ledcWriteTone(PINO_BUZZER, 0);
  rgbLedWrite(RGB_BUILTIN, 0, 0, 0);

  iniciarDisplay();
  iniciarConexao();

  prefsTV.begin("tv_lg", false);
  if (prefsTV.isKey("client_key")) {
    tvClientKey = prefsTV.getString("client_key", "");
  }
}

void loop()
{
  conectividade.update();

  if (WiFi.status() == WL_CONNECTED) {
    if (!tvWebSocketIniciado) {
      webSocketTV.begin(TV_IP, 3000, "/");
      webSocketTV.onEvent(eventoWebSocketTV);
      webSocketTV.setReconnectInterval(5000);
      tvWebSocketIniciado = true;
    }
    webSocketTV.loop();

    static uint32_t ultimoCheckTV_ms = 0;
    if (tvConectada && (millis() - ultimoCheckTV_ms >= INTERVALO_CHECK_TV_MS)) {
      ultimoCheckTV_ms = millis();
      verificarVideoNaTV();
    }
  }

  if (otaIniciado)
  {
    ArduinoOTA.handle();
  }
  verificarBotao();

  /** @brief Amostragem do som (bloqueia JANELA_AMOSTRAGEM_MS por volta) */
  float rms = calcularRMS();
  float decibeis = calcularDecibeis(rms);
  registrarAmostra(rms, decibeis);
  controlarAlertas(decibeis);

  static uint32_t ultimoDisplay_ms = 0;
  if (millis() - ultimoDisplay_ms >= INTERVALO_DISPLAY_MS)
  {
    ultimoDisplay_ms = millis();
    exibirSerial(rms, decibeis);
    exibirLCD(rms, decibeis);
  }

  static uint32_t ultimoEnvio_ms = 0;
  if (millis() - ultimoEnvio_ms > INTERVALO_ENVIO_MS)
  {
    ultimoEnvio_ms = millis();
    enviarNivel();
  }
}

/** @brief Conectividade */
void iniciarConexao()
{
  conectividade.definirPortalAutomatico(true, NOME_PORTAL, SENHA_PORTAL, QNT_FALHAS_ABRIR_PORTAL);

  conectividade.registrarCallbackPortalSalvo(aoSalvarPortal);

  conectividade.registrarCallbackWiFiConectado(aoConectarWiFi);

  conectividade.registrarCallbackWiFiDesconectado(aoDesconectarWiFi);

  conectividade.registrarCallbackMQTTConectado(aoConectarMQTT);

  conectividade.registrarCallbackMQTTDesconectado(aoDesconectarMQTT);

  ConfigAWS configuracaoAWS = {BROKER, PORTA_BROKER, CLIENT_ID, CERT_CA, CERT_DISPOSITIVO, CERT_CHAVE};
  conectividade.beginAWS(WIFI_SALVO, configuracaoAWS, topicos);
}

void aoSalvarPortal(const String &ssid)
{
  Serial.printf("Rede selecionada: %s.\n\r", ssid.c_str());
  Serial.println("WiFi desconectado - tentando reconectar...");
}

void aoConectarWiFi()
{
  Serial.printf("Conectado a rede %s. - IP %s. \n\r", conectividade.ssidAtual().c_str(), WiFi.localIP().toString().c_str());

  configTzTime(FUSO_HORARIO, SERVIDOR_NTP_1, SERVIDOR_NTP_2);

  configurarOTA();

#if TESTE_REDE_NO_BOOT
  /** @brief Teste de DNS e porta */
  IPAddress ip;
  Serial.println(WiFi.hostByName(BROKER, ip) ? "DNS OK." : "DNS FALHOU.");
  WiFiClient teste;
  Serial.println(teste.connect(BROKER, PORTA_BROKER) ? "TCP 8883 OK." : "TCP 8883 FALHOU.");
  teste.stop();
#endif
}

void aoDesconectarWiFi()
{
  Serial.println("WiFi desconectado - tentando reconectar...");
}

void aoConectarMQTT()
{
  Serial.printf("Conectado ao broker %s. Na porta: %d. Como %s.\n\r", BROKER, PORTA_BROKER, CLIENT_ID);
}

void aoDesconectarMQTT()
{
  Serial.println("Broker desconectado - as mensagens serao salvas em fila.");
}

void aoReceberMensagemMQTT(const char *topico, const String &mensagem)
{
  Serial.printf("Recebido em %s. Mensagem: %s\n\r", topico, mensagem.c_str());
}

time_t tempoAgora_posix()
{
  time_t agora = time(nullptr);

  if (agora < TS_MINIMO)
    return 0;

  return agora;
}

void confirmarRecebimentoMensagem(const char *id, bool ok, const String &texto)
{
}

void verificarBotao()
{
  static uint32_t tempoInicioAperto_ms = 0;
  bool estadoBotaoBoot = digitalRead(PINO_BOOT);

  if (estadoBotaoBoot == HIGH)
  {
    tempoInicioAperto_ms = 0;
    return;
  }

  if (tempoInicioAperto_ms == 0)
  {
    tempoInicioAperto_ms = millis();
  }

  uint32_t duracaoAperto = millis() - tempoInicioAperto_ms;

  if (duracaoAperto < TEMPO_BOTAO_ABRIR_PORTAL_MS)
  {
    return;
  }

  if (conectividade.portalAtivo())
  {
    return;
  }

  conectividade.iniciarPortalConfiguracao(NOME_PORTAL, SENHA_PORTAL, TEMPO_PORTAL_SEG);
}

void configurarOTA()
{
  if (otaIniciado)
    return;

  ArduinoOTA.setHostname(NOME_OTA);
  ArduinoOTA.setPassword(SENHA_OTA);

  ArduinoOTA.onStart([]()
                     {
        ledcWriteTone(PINO_BUZZER, 0);
        rgbLedWrite(RGB_BUILTIN, 0, 255, 0); 
        //* LED VERDE: Inicio da atualização 

        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("ATUALIZANDO OTA...");
        Serial.printf("\nOTA: Iniciando atualizacao do firmware...\n"); });

  ArduinoOTA.onEnd([]()
                   {
        rgbLedWrite(RGB_BUILTIN, 0, 0, 0);
        lcd.setCursor(0, 2);
        lcd.print("Concluido! Reiniciando...");
        Serial.printf("\nOTA: Atualizacao concluida com sucesso! Reiniciando...\n"); });

  ArduinoOTA.onProgress([](unsigned int progress, unsigned int total)
                        {
        unsigned int porcentagem = (total > 0) ? (progress * 100UL) / total : 0;
        lcd.setCursor(0, 1);
        lcd.print("Progresso: ");
        lcd.print(porcentagem);
        lcd.print("%   ");
        Serial.printf("OTA: Progresso: %u%%\r", porcentagem); });

  ArduinoOTA.onError([](ota_error_t error)
                     {
        rgbLedWrite(RGB_BUILTIN, 255, 0, 0);
        //* LED VERMELHO: Erro na atualização
        lcd.setCursor(0, 2);
        lcd.print("Erro no OTA: ");
        lcd.print(error);
        Serial.printf("\nOTA Erro[%u] durante a transferencia.\n", error); });

  ArduinoOTA.begin();
  otaIniciado = true;
  Serial.printf("OTA: Pronto! Hostname: %s local.\n\r", NOME_OTA);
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

/** @note Calcula o RMS (intensidade real do som) a partir da variação das leituras do microfone (MAX9814) */
float calcularRMS()
{
  static int leituras[MAX_AMOSTRAS];

  unsigned long inicio = millis();
  long soma = 0;
  int amostras = 0;

  while (millis() - inicio < JANELA_AMOSTRAGEM_MS && amostras < MAX_AMOSTRAS)
  {
    int val = analogRead(PINO_MIC);
    leituras[amostras] = val;
    soma += val;
    amostras++;
  }

  float media = (float)soma / amostras;

  double somaQuadrados = 0;
  for (int i = 0; i < amostras; i++)
  {
    double diff = leituras[i] - media;
    somaQuadrados += diff * diff;
  }

  float rms = sqrt(somaQuadrados / amostras);
  if (rms < 1.0)
    rms = 1.0;

  return rms;
}

float calcularDecibeis(float rms)
{
  float decibeis = 20.0 * log10(rms) + 42.0;
  return constrain(decibeis, 30.0, 115.0);
}

/** @note Acumula a leitura para a media/pico enviados no próximo pub */
void registrarAmostra(float rms, float decibeis)
{
  ultimoRms = rms;
  ultimoDecibeis = decibeis;

  if (janela.amostras == 0 || decibeis > janela.pico)
  {
    janela.pico = decibeis;
  }
  janela.soma += decibeis;
  janela.amostras++;
}

const char *classificarRuido(float decibeis)
{
  if (decibeis > LIMITE_VERMELHO)
    return "critico";
  if (decibeis > LIMITE_AZUL)
    return "alto";
  return "normal";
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

  Serial.printf("RMS: %.0f\t| Decibeis: %.1f dB | [%s]%s\n\r", rms, decibeis, barraOnda, status);
}

void exibirLCD(float rms, float decibeis)
{
  //* Linha 0: Valor do RMS
  lcd.setCursor(0, 0);
  lcd.print("RMS: ");
  lcd.print(rms, 0);
  lcd.print("          ");

  //* Linha 1: Valor dos Decibeis
  lcd.setCursor(0, 1);
  lcd.print("Decibeis: ");
  lcd.print(decibeis, 1);
  lcd.print(" dB   ");

  //* Linha 2: Onda visual completa
  int tamanhoOndaLCD = map((int)decibeis, 30, 115, 0, 18);
  tamanhoOndaLCD = constrain(tamanhoOndaLCD, 0, 18);

  lcd.setCursor(0, 2);
  lcd.print("[");
  for (int i = 0; i < 18; i++)
  {
    lcd.print(i < tamanhoOndaLCD ? "#" : "-");
  }
  lcd.print("]");

  //* Linha 3: Status / Aviso de Barulho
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
  /** @note So atua no LED/buzzer quando o nivel muda */
  static int8_t nivelAnterior = -1;
  int8_t nivel = (decibeis > LIMITE_VERMELHO) ? 2 : (decibeis > LIMITE_AZUL) ? 1
                                                                             : 0;
  if (nivel == nivelAnterior)
    return;
  nivelAnterior = nivel;

  switch (nivel)
  {
  case 2:
    rgbLedWrite(RGB_BUILTIN, 255, 0, 0); //* VERMELHO (> 100 dB)
    ledcWriteTone(PINO_BUZZER, 2700);
    break;
  case 1:
    rgbLedWrite(RGB_BUILTIN, 0, 80, 255); //* AZUL (85 a 100 dB)
    ledcWriteTone(PINO_BUZZER, 0);
    break;
  default:
    rgbLedWrite(RGB_BUILTIN, 0, 0, 0); //* APAGADO (<= 85 dB)
    ledcWriteTone(PINO_BUZZER, 0);
    break;
  }
}

static float arredondar1(float valor)
{
  return roundf(valor * 10.0f) / 10.0f;
}

void enviarNivel()
{
  if (janela.amostras == 0)
    return;

  float decibeisMedio = janela.soma / janela.amostras;
  float decibeisPico = janela.pico;

  static uint16_t sequencia = 0;
  JsonDocument doc;
  doc["dispositivo"] = CLIENT_ID;
  doc["sala_id"] = SALA_ID;
  doc["seq"] = sequencia++;
  doc["decibeis"] = arredondar1(ultimoDecibeis);         //* Ultimo valor lido (mais recente)
  doc["decibeis_medio"] = arredondar1(decibeisMedio);    //* Media desde o ultimo envio
  doc["decibeis_pico"] = arredondar1(decibeisPico);      //* Maior valor desde o ultimo envio
  doc["rms"] = (int)lroundf(ultimoRms);                  //* Valor RMS
  doc["status_ruido"] = classificarRuido(decibeisMedio); //* normal | alto | critico
  doc["rssi"] = WiFi.RSSI();                             //* Sinal de rede wifi do esp32

  time_t ts = tempoAgora_posix();
  if (ts > 0)
    doc["timestamp"] = (uint32_t)ts;
  else
    doc["timestamp"] = nullptr;

  if (doc.overflowed())
  {
    Serial.println("JSON: memoria insuficiente.");
    return;
  }

  String json;
  json.reserve(256);
  serializeJson(doc, json);

  bool enviou = conectividade.publicar(IDX_PUB_NIVEL, json); //* Tópico: sala/10/nivel
  Serial.printf("Json %s: %s\n\r", enviou ? "enviado com sucesso!" : "na fila.", json.c_str());

  // Ajusta volume automaticamente se houver video em reproducao na TV
  if (tvConectada && videoEmReproducao) {
    if (decibeisMedio > LIMITE_VERMELHO) {        // > 100 dB
      definirVolumeTV(50);
      enviarToastTV("Ruido critico na sala: Volume ajustado para 50");
    } else if (decibeisMedio > LIMITE_AZUL) {     // > 85 dB
      definirVolumeTV(35);
      enviarToastTV("Ruido alto na sala: Volume ajustado para 35");
    } else {                                      // Normal (<= 85 dB)
      definirVolumeTV(20);
    }
  }

  // Adiciona no JSON enviado para a AWS (DynamoDB) se o video estava tocando:
  doc["video_reproducao"] = videoEmReproducao;
  doc["volume_tv"] = volumeAtualTV;

  //* Reinicia a janela estatística
  janela.soma = 0.0f;
  janela.pico = 0.0f;
  janela.amostras = 0;
}
