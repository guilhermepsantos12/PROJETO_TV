/**
 * @file 261210_TV_SALA_ATUADOR
 * @brief ESP 2 - Receptor central e emissor infravermelho.
 *        Assina os comandos do ESP 1 (sensor) e do ESP 3 (controle) e dispara o IR.
 * @author Mariana de Oliveira Carneiro.
 * @date 2026-12-10
 * @version 2.0.0
 */

#include <Arduino.h>
#include <ConectividadeESP32.h>
#include <WiFi.h>
#include <ArduinoJson.h>
#include <IRremote.hpp>
#include <time.h>

//* ====================
//* >>> PROTOTIPAGEM <<<
//* ====================

//* ---------- Conectividade ----------
void iniciarConexao();
void aoSalvarPortal(const String &ssid);
void aoConectarWiFi();
void aoDesconectarWiFi();
void aoConectarMQTT();
void aoDesconectarMQTT();
time_t tempoAgora_posix();
void aoReceberMensagemMQTT(const char *topico, const String &mensagem);
void confirmarRecebimentoMensagem(const char *id, bool ok, const String &texto);
void verificarBotaoPortal();

//* ---------- Comandos da TV ----------
void enviarIR(uint8_t comando);
void processarComandoVolume(const String &acao, const char *origem);
void aplicarMudo(bool novoEstado);

//* ==============
//* >>> PORTAL <<<
//* ==============
#define NOME_PORTAL "tv-sala-sub"
#define SENHA_PORTAL nullptr
const uint8_t QNT_FALHAS_ABRIR_PORTAL = 3;
const uint32_t TEMPO_PORTAL_SEG = 120;
const int PINO_BOOT = 0;
const uint32_t TEMPO_BOTAO_ABRIR_PORTAL_MS = 3000;

//* ===========
//* >>> AWS <<<
//* ===========
#define BROKER "afp9p6s0558q6-ats.iot.us-east-1.amazonaws.com"
#define PORTA_BROKER 8883
#define CLIENT_ID "ESP2_Atuador"
#define CERT_CA "/certs/AmazonRootCA1.pem"
#define CERT_DISPOSITIVO "/certs/certificate.pem.crt"
#define CERT_CHAVE "/certs/private.pem.key"

//* =======================
//* >>> TÓPICOS GLOBAIS <<<
//* =======================
#define TOPICO_SENSOR_VOLUME "sala/tv/sensor_volume"
#define TOPICO_CONTROLE "sala/tv/controle"
#define TOPICO_MUDO "sala/tv/mudo"

const char *TOPICO_PUB[] = {nullptr};
const char *TOPICO_SUB[] = {TOPICO_SENSOR_VOLUME, TOPICO_CONTROLE, TOPICO_MUDO};

ConfigTopicos topicos = {TOPICO_PUB, 0, TOPICO_SUB, 3};

//* ---------- Infravermelho ----------
const uint8_t pin_infraLed = 21;

const uint16_t LG_ADDRESS = 0x04;
const uint8_t CMD_VOL_UP = 0x02;
const uint8_t CMD_VOL_DOWN = 0x03;
const uint8_t CMD_MUTE = 0x09;

//* ---------- Estado ----------
const int VOLUME_MIN = 0;
const int VOLUME_MAX = 100;
const int VOLUME_INICIAL = 20;
const int VOLUME_PASSO = 1;

bool tvMutada = false;               
int volumeAtual = VOLUME_INICIAL;   

const uint32_t JANELA_SINCRONIA_MS = 2000;
uint32_t instanteMqttConectado_ms = 0;

void setup()
{
  Serial.begin(115200);

  pinMode(PINO_BOOT, INPUT_PULLUP);

  IrSender.begin(pin_infraLed);

  iniciarConexao();
}

void loop()
{
  conectividade.update();
  verificarBotaoPortal();
}

//* ===========================================
//* >>> ENVIO INFRAVERMELHO E REGRAS DA TV <<<
//* ===========================================

void enviarIR(uint8_t comando)
{
  IrSender.sendNEC(LG_ADDRESS, comando, 0);

  Serial.print("Comando IR enviado: 0x");
  Serial.println(comando, HEX);
}

//* ---------- Processa VOLUME_UP / VOLUME_DOWN vindos do ESP 1 (sensor) ou do ESP 3 (controle). ----------
void processarComandoVolume(const String &acao, const char *origem)
{
  //! >>> TRAVA DE MODO MUDO <<<
  if (tvMutada)
  {
    Serial.printf("TV MUDA: comando %s (%s) descartado.\n\r", acao.c_str(), origem);
    return;
  }
  //! >>> FIM DA TRAVA <<<

  if (acao == "VOLUME_UP")
  {
    enviarIR(CMD_VOL_UP);
    volumeAtual = constrain(volumeAtual + VOLUME_PASSO, VOLUME_MIN, VOLUME_MAX);
    Serial.printf("[%s] Volume aumentado -> %d\n\r", origem, volumeAtual);
  }
  else if (acao == "VOLUME_DOWN")
  {
    enviarIR(CMD_VOL_DOWN);
    volumeAtual = constrain(volumeAtual - VOLUME_PASSO, VOLUME_MIN, VOLUME_MAX);
    Serial.printf("[%s] Volume diminuido -> %d\n\r", origem, volumeAtual);
  }
  else
  {
    Serial.printf("Acao de volume desconhecida ignorada: %s\n\r", acao.c_str());
  }
}

void aplicarMudo(bool novoEstado)
{
  if (novoEstado == tvMutada)
  {
    Serial.printf("Mudo ja estava %s - nada a fazer.\n\r", tvMutada ? "ATIVO" : "DESATIVADO");
    return;
  }

  tvMutada = novoEstado;

  bool sincronia = (millis() - instanteMqttConectado_ms) < JANELA_SINCRONIA_MS;
  if (sincronia)
  {
    Serial.printf("Estado de mudo restaurado (retido): %s (sem IR).\n\r", tvMutada ? "MUTE_ON" : "MUTE_OFF");
    return;
  }

  enviarIR(CMD_MUTE);
  Serial.printf("MQTT -> %s. Volume %s.\n\r", tvMutada ? "MUTE_ON" : "MUTE_OFF", tvMutada ? "BLOQUEADO" : "liberado");
}

//* ====================================
//* >>> CALLBACK DO SUBSCRIBE (MQTT) <<<
//* ====================================
void aoReceberMensagemMQTT(const char *topico, const String &mensagem)
{
  Serial.printf("Recebido em %s. Mensagem: %s\n\r", topico, mensagem.c_str());

  String texto = mensagem;
  texto.trim();

  //* ---------- Topico: sala/tv/mudo ----------
  if (strcmp(topico, TOPICO_MUDO) == 0)
  {
    texto.toUpperCase();
    if (texto == "MUTE_ON")
      aplicarMudo(true);
    else if (texto == "MUTE_OFF")
      aplicarMudo(false);
    else
      Serial.printf("Comando de mudo desconhecido ignorado: %s\n\r", texto.c_str());
    return;
  }

  //* ---------- Topico: sala/tv/sensor_volume (ESP 1) ----------
  if (strcmp(topico, TOPICO_SENSOR_VOLUME) == 0)
  {
    texto.toUpperCase();
    processarComandoVolume(texto, "sensor");
    return;
  }

  //* ---------- Topico: sala/tv/controle (ESP 3) ----------
  if (strcmp(topico, TOPICO_CONTROLE) == 0)
  {
    String acao = texto;
    if (texto.startsWith("{"))
    {
      JsonDocument doc;
      if (deserializeJson(doc, texto) != DeserializationError::Ok)
      {
        Serial.println("JSON de controle invalido - ignorado.");
        return;
      }
      acao = doc["acao"] | "";
    }
    acao.toUpperCase();
    processarComandoVolume(acao, "controle");
    return;
  }
}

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
}

void aoConectarWiFi()
{
  Serial.printf("Conectado a rede %s. - IP %s.\n\r", conectividade.ssidAtual().c_str(), WiFi.localIP().toString().c_str());
}

void aoDesconectarWiFi()
{
  Serial.println("WiFi desconectado - tentando reconectar...");
}

void aoConectarMQTT()
{
  instanteMqttConectado_ms = millis(); 
  Serial.printf("Conectado ao broker %s. Porta: %d. Como %s.\n\r", BROKER, PORTA_BROKER, CLIENT_ID);
}

void aoDesconectarMQTT()
{
  Serial.println("Broker desconectado - tentando reconectar...");
}

time_t tempoAgora_posix()
{
  return time(nullptr);
}

void confirmarRecebimentoMensagem(const char *id, bool ok, const String &texto)
{
}

void verificarBotaoPortal()
{
  static uint32_t tempoInicioAperto_ms = 0;

  if (digitalRead(PINO_BOOT) == HIGH)
  {
    tempoInicioAperto_ms = 0;
    return;
  }

  if (tempoInicioAperto_ms == 0)
  {
    tempoInicioAperto_ms = millis();
  }

  if (millis() - tempoInicioAperto_ms < TEMPO_BOTAO_ABRIR_PORTAL_MS)
    return;

  if (conectividade.portalAtivo())
    return;

  conectividade.iniciarPortalConfiguracao(NOME_PORTAL, SENHA_PORTAL, TEMPO_PORTAL_SEG);
}
