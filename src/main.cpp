/**
 * @file 261210_TV_SALA_CONTROLE
 * @brief ESP 3 - Controle remoto fisico e gerenciador de estado.
 *        Le os botoes e publica os comandos via MQTT.
 * @author Mariana de Oliveira Carneiro.
 * @date 2026-12-10
 * @version 1.0.0
 */

#include <Arduino.h>
#include <ConectividadeESP32.h>
#include <WiFi.h>
#include <ArduinoJson.h>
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

//* ---------- Controle ----------
void alternarMudo();
void alterarVolume(bool aumentar);
bool publicarMudoRetido(const char *payload);
void definirModoMudo(bool mudo);

//* ==============
//* >>> PORTAL <<<
//* ==============
#define NOME_PORTAL "tv-sala-ctrl"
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
#define CLIENT_ID "ESP3_Controle_Remoto" //* Client ID unico deste ESP
#define CERT_CA "/certs/AmazonRootCA1.pem"
#define CERT_DISPOSITIVO "/certs/certificate.pem.crt"
#define CERT_CHAVE "/certs/private.pem.key"

//* =======================
//* >>> TÓPICOS GLOBAIS <<<
//* =======================
#define TOPICO_CONTROLE "sala/tv/controle"
#define TOPICO_MUDO "sala/tv/mudo"

const char *TOPICO_PUB[] = {TOPICO_CONTROLE, TOPICO_MUDO};
const char *TOPICO_SUB[] = {TOPICO_MUDO};

enum IndicePub : uint8_t
{
  IDX_PUB_CONTROLE = 0,
  IDX_PUB_MUDO = 1
};

ConfigTopicos topicos = {TOPICO_PUB, 2, TOPICO_SUB, 1};

//* ---------- Pinos ----------
const uint8_t pin_ledMute = 40;

const uint8_t Btn_Aumentar = 42;
const uint8_t Btn_Diminuir = 41;
const uint8_t Btn_Mutar = 39;

//* ---------- Debounce ----------
const unsigned long DEBOUNCE_MS = 50;

struct Botao
{
  uint8_t pino;
  bool estadoAtual;
  bool ultimaLeitura;
  unsigned long tempoDebounce;
};

Botao botaoVolume = {Btn_Aumentar, HIGH, HIGH, 0};
Botao botaoVolumeDown = {Btn_Diminuir, HIGH, HIGH, 0};
Botao botaoMute = {Btn_Mutar, HIGH, HIGH, 0};
bool pressionado(Botao &botao);

//* ---------- Estado ----------
const int VOLUME_MIN = 0;
const int VOLUME_MAX = 100;
const int VOLUME_INICIAL = 20;
const int VOLUME_PASSO = 1;

int volumeAtual = VOLUME_INICIAL;
bool modoMudo = false; 
bool mqttOnline = false;

void setup()
{
  Serial.begin(115200);

  pinMode(PINO_BOOT, INPUT_PULLUP);

  pinMode(Btn_Aumentar, INPUT_PULLUP);
  pinMode(Btn_Diminuir, INPUT_PULLUP);
  pinMode(Btn_Mutar, INPUT_PULLUP);

  pinMode(pin_ledMute, OUTPUT);
  digitalWrite(pin_ledMute, LOW);

  iniciarConexao();
}

void loop()
{
  conectividade.update();
  verificarBotaoPortal();

  if (pressionado(botaoMute))
  {
    alternarMudo();
  }

  if (pressionado(botaoVolume))
  {
    alterarVolume(true);
  }

  if (pressionado(botaoVolumeDown))
  {
    alterarVolume(false);
  }
}

//* ==========================
//* >>> LEITURA DOS BOTOES <<<
//* ==========================

bool pressionado(Botao &botao)
{
  bool leitura = digitalRead(botao.pino);

  if (leitura != botao.ultimaLeitura)
  {
    botao.tempoDebounce = millis();
    botao.ultimaLeitura = leitura;
  }

  if ((millis() - botao.tempoDebounce) >= DEBOUNCE_MS)
  {
    if (leitura != botao.estadoAtual)
    {
      botao.estadoAtual = leitura;

      if (botao.estadoAtual == LOW)
      {
        return true;
      }
    }
  }

  return false;
}

//* =====================
//* >>> MUDO E VOLUME <<<
//* =====================

void definirModoMudo(bool mudo)
{
  modoMudo = mudo;
  digitalWrite(pin_ledMute, modoMudo ? HIGH : LOW);
}

bool publicarMudoRetido(const char *payload)
{
  return conectividade.publicar(IDX_PUB_MUDO, String(payload), true);
}

/** @brief Botao Mudo: alterna o estado e publica MUTE_ON / MUTE_OFF (retain) */
void alternarMudo()
{
  if (!mqttOnline)
  {
    Serial.println("MQTT offline: clique de mudo ignorado.");
    return;
  }

  definirModoMudo(!modoMudo);

  const char *payload = modoMudo ? "MUTE_ON" : "MUTE_OFF";
  bool enviou = publicarMudoRetido(payload);

  Serial.printf("%s -> %s: %s\n\r",
                modoMudo ? "TV mutada - volume bloqueado" : "TV com som - volume liberado",
                payload, enviou ? "enviado!" : "na fila.");
}

void alterarVolume(bool aumentar)
{
  //! >>> TRAVA DE MODO MUDO <<<
  if (modoMudo)
  {
    Serial.println("TV MUDA: clique de volume ignorado.");
    return;
  }
  //! >>> FIM DA TRAVA <<<

  if (!mqttOnline)
  {
    Serial.println("MQTT offline: clique de volume ignorado.");
    return;
  }

  volumeAtual = constrain(volumeAtual + (aumentar ? VOLUME_PASSO : -VOLUME_PASSO), VOLUME_MIN, VOLUME_MAX);

  JsonDocument doc;
  doc["acao"] = aumentar ? "VOLUME_UP" : "VOLUME_DOWN";
  doc["volume"] = volumeAtual;

  String json;
  json.reserve(64);
  serializeJson(doc, json);

  bool enviou = conectividade.publicar(IDX_PUB_CONTROLE, json); 
  Serial.printf("Controle %s: %s\n\r", enviou ? "enviado!" : "na fila.", json.c_str());
}

//* ===================================
//* >>> CALLBACK DO SUBSCRIBE (MQTT) <<<
//* ===================================

void aoReceberMensagemMQTT(const char *topico, const String &mensagem)
{
  Serial.printf("Recebido em %s. Mensagem: %s\n\r", topico, mensagem.c_str());

  if (strcmp(topico, TOPICO_MUDO) != 0)
    return;

  String texto = mensagem;
  texto.trim();
  texto.toUpperCase();

  if (texto == "MUTE_ON")
    definirModoMudo(true);
  else if (texto == "MUTE_OFF")
    definirModoMudo(false);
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
  mqttOnline = true;
  Serial.printf("Conectado ao broker %s. Porta: %d. Como %s.\n\r", BROKER, PORTA_BROKER, CLIENT_ID);
}

void aoDesconectarMQTT()
{
  mqttOnline = false;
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
