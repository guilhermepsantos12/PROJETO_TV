#include <Arduino.h>

// ========================================
// PINOS
// ========================================

const uint8_t LED_TESTE = 3;
const uint8_t BTN_BOOT  = 0;  // Botao BOOT da propria placa (GPIO 0)

// ========================================
// CONFIGURACAO DE DEBOUNCE E ESTADO
// ========================================

const unsigned long DEBOUNCE_MS = 50;

bool estadoBotao   = HIGH;
bool ultimaLeitura = HIGH;
unsigned long tempoDebounce = 0;

bool estadoLed = false;

// ========================================
// LEITURA DO BOTAO COM DEBOUNCE
// ========================================

bool botaoPressionado() {
  bool leitura = digitalRead(BTN_BOOT);

  if (leitura != ultimaLeitura) {
    tempoDebounce = millis();
    ultimaLeitura = leitura;
  }

  if ((millis() - tempoDebounce) >= DEBOUNCE_MS) {
    if (leitura != estadoBotao) {
      estadoBotao = leitura;

      if (estadoBotao == LOW) {
        return true;
      }
    }
  }

  return false;
}

// ========================================
// SETUP
// ========================================

void setup() {
  Serial.begin(115200);

  pinMode(BTN_BOOT, INPUT_PULLUP);
  pinMode(LED_TESTE, OUTPUT);
  digitalWrite(LED_TESTE, LOW);

  Serial.println("Teste de LED iniciado!");
  Serial.println("Pressione o botao BOOT para ligar/desligar o LED no GPIO 12.");
}

// ========================================
// LOOP
// ========================================

void loop() {
  if (botaoPressionado()) {
    estadoLed = !estadoLed;
    digitalWrite(LED_TESTE, estadoLed ? HIGH : LOW);

    Serial.println(estadoLed ? "LED ACESO" : "LED APAGADO");
  }
}