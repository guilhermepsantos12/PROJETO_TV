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

/** @brief Configurações do portal */
#define NOME_PORTAL "pjtv"
#define SENHA_PORTAL nullptr
const uint8_t QNT_FALHAS_ABRIR_PORTAL = 3;
const uint32_t TEMPO_PORTAL_SEG = 120;

/** @brief Configurações da AWS */
#define BROKER ""
#define PORTA_BROKER 8883
#define CLIENT_ID "esp32-pjtv"
#define BASE_TOPICO "senai134/pjtv"
#define CERT_CA ""
#define CERT_DISPOSITIVO ""
#define CERT_CHAVE ""
const uint32_t INTERVALO_ENVIO_MS = 5000LU;

/** @brief Configurações do relógio */
#define FUSO_HORARIO "<-03>3"
#define SERVIDOR_NTP_1 "pool.ntp.org"
#define SERVIDOR_NTP_2 "time.google.com"
const time_t TS_MINIMO = 1767225600LL;

/** @brief Tópicos globais */
const char *TOPICO_PUB[] = {
    BASE_TOPICO "/volume",};

const char *TOPICO_SUB[] = {
    BASE_TOPICO "/sensor"};
