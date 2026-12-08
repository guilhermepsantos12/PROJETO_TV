/**
 * @file 261204_Projeto_TV
 * @brief
 * @author Mariana de Oliveira Carneiro
 * @date 2026-12-04
 * @version 1.0.0
 */

#include <Arduino.h>
#include <ConectividadeESP32.h>
#include <time.h>
#include <ArduinoJson.h>

/** @brief Prototipagem */
void aoSalvarPortal(const String &ssid);
void aoConectarWiFi();
void aoDesconectarWiFi();
void iniciarConexao();
void verificarBotao();
void aoConectarMQTT();
void aoDesconectarMQTT();
void enviarNivel(float dbMedio);
void enviarPico(float dbPico, float dbMedio, uint32_t duracaoMs);
void enviarComandoTv(int volume);
void aoReceberMensagemMQTT(const char *topico, const String &mensagem);
void confirmarRecebimentoMensagem(const char *id, bool ok, const String &texto);
time_t tempoAgora_posix();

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

/** @brief Tópicos globais */
const char *TOPICO_PUB[] = {
    BASE_TOPICO_SALA "/pico",
    BASE_TOPICO_SALA "/nivel",
    BASE_TOPICO_SALA "/status",
    BASE_TOPICO_TV "/comando"};

const char *TOPICO_SUB[] = {
    BASE_TOPICO_SALA "/config",
    BASE_TOPICO_TV "/estado"};

ConfigTopicos topicos = {TOPICO_PUB, 4, TOPICO_SUB, 2};

/** @brief Configurações do hardware */
const int PINO_BOOT = 0;
const uint32_t TEMPO_BOTAO_ABRIR_PORTAL_MS = 3000;

void setup()
{
    Serial.begin(115200);
    pinMode(PINO_BOOT, INPUT_PULLUP);
    iniciarConexao();
}

void loop()
{
    conectividade.update();
    verificarBotao();

    static uint32_t ultimoEnvio_ms = 0;
    if (millis() - ultimoEnvio_ms > INTERVALO_ENVIO_MS)
    {
        ultimoEnvio_ms = millis();
        enviarNivel();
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
    Serial.printf("Rede selecionada: %s\n\r", ssid.c_str());
    Serial.println("WiFi desconectado - tentando reconectar..");
}

void aoConectarWiFi()
{
    Serial.printf("Conectado a %s - IP %s \n\r", conectividade.ssidAtual().c_str(), WiFi.localIP().toString().c_str());

    configTzTime(FUSO_HORARIO, SERVIDOR_NTP_1, SERVIDOR_NTP_2);
}

void aoDesconectarWiFi()
{
    Serial.println("WiFi desconectado - tentando reconectar..");
}

void aoConectarMQTT()
{
    Serial.printf("Conectado ao broker %s:%d como %s\n\r", BROKER, PORTA_BROKER, CLIENT_ID);
}

void aoDesconectarMQTT()
{
    Serial.println("Broker desconectado - as mensagens vao ser salvas em fila.");
}

static float arredonda1(float v) { return roundf(v * 10.0f) / 10.0f; }

void enviarNivel(float dbMedio)
{
    static uint16_t sequencia = 0;

    JsonDocument doc;
    doc["dispositivo"] = CLIENT_ID;
    doc["seq"] = sequencia++;
    doc["db_medio"] = arredonda1(dbMedio);
    doc["rssi"] = WiFi.RSSI();
    doc["timestamp"] = (uint32_t)tempoAgora_posix();

    String json;
    serializeJson(doc, json);

    bool enviou = conectividade.publicar(1, json);
    Serial.printf("Nivel %s: %s\n\r", enviou ? "enviado" : "na fila", json.c_str());
}

void enviarPico(float dbPico, float dbMedio, uint32_t duracaoMs)
{
    static uint16_t sequencia = 0;

    JsonDocument doc;
    doc["dispositivo"] = CLIENT_ID;
    doc["sala_id"] = SALA_ID;
    doc["seq"] = sequencia++;
    doc["db_pico"] = arredonda1(dbPico);
    doc["db_medio"] = arredonda1(dbMedio);
    doc["duracao_ms"] = duracaoMs;
    doc["rssi"] = WiFi.RSSI();
    doc["timestamp"] = (uint32_t)tempoAgora_posix();

    String json;
    serializeJson(doc, json);

    bool enviou = conectividade.publicar(0, json);
    Serial.printf("Pico %s: %s\n\r", enviou ? "enviado" : "na fila", json.c_str());
}

void enviarComandoTv(int volume)
{
    static uint16_t sequencia = 0;

    JsonDocument doc;
    doc["dispositivo"] = CLIENT_ID;
    doc["seq"] = sequencia++;
    doc["volume"] = volume;
    doc["origem"] = "auto";
    doc["timestamp"] = (uint32_t)tempoAgora_posix();

    String json;
    serializeJson(doc, json);

    bool enviou = conectividade.publicar(3, json);
    Serial.printf("Comando TV %s: %s\n\r", enviou ? "enviado" : "na fila", json.c_str());
}

void aoReceberMensagemMQTT(const char *topico, const String &mensagem)
{
    Serial.printf("Recebido e, %s: %s\n\r", topico, mensagem.c_str());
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