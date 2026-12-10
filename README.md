# ControleInteligenteTV

Sistema de controle inteligente para televisões de salas de aula, desenvolvido utilizando **ESP32-S3 e linguagem C/C++**. Permite controlar as principais funções da televisão por botões físicos e comunicação infravermelha, além de possibilitar atualizações remotas do firmware por Wi-Fi utilizando OTA.

```ini
Autores: Daniel dos Santos Costa
         Felipe Garcez Zigon
         Guilherme Pereira Neves dos Santos
         Gustavo Rosa Viana
         Mariana de Oliveira Carneiro
         Murilo Soares Fernandes

```

> **Hardware:** ESP32-S3 · Televisão LG Smart 4K 75"
> **Linguagem:** C/C++ · Framework Arduino
> **Comunicação:** Infravermelho (NEC) e Wi-Fi
> **Atualização:** ArduinoOTA

---

## Sumário

- [Objetivo](#objetivo)
- [Funcionalidades](#funcionalidades)
- [Tecnologias e Bibliotecas](#tecnologias-e-bibliotecas)
- [Hardware](#hardware)
- [Mapeamento dos Pinos](#mapeamento-dos-pinos)
- [PlatformIO](#platformio)
- [Comunicação Infravermelha](#comunicação-infravermelha)
- [Controle dos Botões](#controle-dos-botões)
- [Atualização OTA](#atualização-ota)
- [Estados do Sistema](#estados-do-sistema)
- [Regras de Negócio](#regras-de-negócio)
- [Requisitos Funcionais](#requisitos-funcionais)
- [Requisitos Não Funcionais](#requisitos-não-funcionais)
- [Histórias de Usuário](#histórias-de-usuário)
- [Próximos Passos](#próximos-passos)

---

## Objetivo

Facilitar o controle das televisões utilizadas nas salas de aula do SENAI, substituindo a necessidade de utilizar um controle remoto convencional por um sistema baseado em ESP32-S3.

O dispositivo permite ligar e desligar a televisão, controlar o volume, silenciar o áudio e alternar entre entradas por meio de botões físicos.

Além disso, o projeto prevê o monitoramento do ruído ambiente, ajuste automático de volume e integração com serviços da AWS.

---

## Funcionalidades

- **Power:** liga e desliga a televisão.
- **Volume +:** aumenta o volume.
- **Volume -:** diminui o volume.
- **Mute:** silencia e reativa o áudio.
- **Entradas:** alterna entre as entradas da televisão.
- **LED indicador:** previsto para sinalizar estados específicos, como televisão silenciada.
- **Debounce:** evita leituras duplicadas dos botões.
- **Wi-Fi:** conecta o ESP32 à rede configurada.
- **OTA:** permite atualizar o firmware remotamente.
- **Monitor Serial:** apresenta informações sobre comandos, conexão e atualizações.

**Funcionalidades planejadas:** monitoramento de ruído, display LCD, integração AWS e ajuste automático de volume.

---

## Tecnologias e Bibliotecas

| Tecnologia / Biblioteca | Função |
|---|---|
| ESP32-S3 | Microcontrolador principal. |
| C/C++ | Linguagem de programação. |
| Arduino Framework | Ambiente de desenvolvimento. |
| IRremote | Envio de comandos infravermelhos. |
| WiFi.h | Conexão com redes Wi-Fi. |
| ESPmDNS.h | Suporte à identificação do dispositivo na rede. |
| WiFiUdp.h | Comunicação UDP. |
| ArduinoOTA.h | Atualização remota do firmware. |
| PlatformIO | Gerenciamento e compilação do projeto. |
| Git e GitHub | Controle de versão e armazenamento do código. |

---

## Hardware

![Circuito do projeto Tinkercad](docs/tinkercad.png)

### Componentes

| Componente | Quantidade |
|---|---:|
| ESP32-S3 | 1 |
| Emissor infravermelho | 1 |
| Botões físicos | 5 |
| LED indicador | 1 |
| Sensor MAX9814 | 1 (previsto) |
| Display LCD 20x4 | 1 (previsto) |
| Protoboard grande | 1 |
| Televisão LG Smart 4K 75" | 1 |

### Mapeamento dos Pinos

| Componente | GPIO |
|---|---:|
| Emissor infravermelho | 6 (código inicial) / 4 (código OTA) |
| Botão Power | 14 (código inicial) / 146 (código OTA enviado) |
| Botão Volume + | 13 |
| Botão Volume - | 12 |
| Botão Mute | 11 |
| Botão Entradas | 10 |
| LED indicador | 18 (código inicial) |

> **Atenção:** os dois códigos apresentam diferenças nos pinos do emissor infravermelho e do botão Power. É necessário padronizar essas configurações antes da montagem definitiva. O GPIO 146 também precisa ser conferido, pois pode ser uma declaração incorreta.

---

## PlatformIO

Configuração sugerida para o ambiente ESP32-S3 com Arduino Framework:

```ini
[env:esp32-s3-devkitc1-n16r8]
platform = espressif32
board = esp32-s3-devkitc1-n16r8
framework = arduino

monitor_speed = 115200

lib_deps =
    z3t0/IRremote
```

A biblioteca IRremote é responsável pelo envio dos comandos infravermelhos.

As bibliotecas WiFi, ESPmDNS, WiFiUDP e ArduinoOTA fazem parte do ambiente ESP32 Arduino.

---

## Comunicação Infravermelha

A comunicação com a televisão utiliza a biblioteca **IRremote**, com envio de comandos pelo protocolo NEC.

### Configurações

```cpp
const uint16_t LG_ADDRESS = 0x04;

const uint8_t CMD_POWER = 0x08;
const uint8_t CMD_VOL_UP = 0x02;
const uint8_t CMD_VOL_DOWN = 0x03;
const uint8_t CMD_MUTE = 0x09;
const uint8_t CMD_INPUT = 0x0B;
```

Os códigos apresentados são candidatos e precisam ser validados na televisão utilizada.

### Função de envio

```cpp
void enviarIR(uint8_t comando) {

    IrSender.sendNEC(LG_ADDRESS, comando, 0);

    Serial.print("Comando IR enviado: 0x");
    Serial.println(comando, HEX);
}
```

### Comandos disponíveis

| Comando | Função |
|---|---|
| POWER | Liga/desliga a televisão. |
| VOL_UP | Aumenta o volume. |
| VOL_DOWN | Diminui o volume. |
| MUTE | Silencia ou reativa o áudio. |
| INPUT | Alterna a entrada. |

---

## Controle dos Botões

Os cinco botões utilizam a configuração `INPUT_PULLUP`, permitindo identificar o pressionamento por meio de uma leitura LOW.

### Estrutura dos botões

```cpp
struct Botao {
    uint8_t pino;
    bool estadoAtual;
    bool ultimaLeitura;
    unsigned long tempoDebounce;
};
```

Cada botão possui seu próprio estado e controle de tempo.

### Debounce

O projeto utiliza um intervalo de 50 milissegundos para evitar que oscilações elétricas sejam interpretadas como múltiplos pressionamentos.

```cpp
const unsigned long DEBOUNCE_MS = 50;
```

### Funções de controle

| Função | Responsabilidade |
|---|---|
| `powerTV()` | Envia o comando de energia e alterna o estado estimado da TV. |
| `volumeMais()` | Envia o comando de aumentar volume. |
| `volumeMenos()` | Envia o comando de diminuir volume. |
| `muteTV()` | Envia o comando MUTE e alterna o estado estimado do áudio. |
| `alternarEntrada()` | Envia o comando de troca de entrada. |
| `pressionado()` | Verifica se um botão foi pressionado, aplicando debounce. |
| `enviarIR()` | Realiza o envio dos comandos infravermelhos. |

---

## Atualização OTA

O projeto utiliza a biblioteca **ArduinoOTA** para permitir atualizações remotas do firmware por meio da rede Wi-Fi.

### Configurações

```cpp
const char* ssid = "SENAI EDUCACIONAL";
const char* hostnameOTA = "Controle-LG-ESP32";
```

### Funcionamento

1. O ESP32 tenta conectar-se à rede Wi-Fi.
2. A conexão possui um limite de tentativa de 10 segundos.
3. Caso consiga conectar, o serviço OTA é inicializado.
4. O dispositivo fica disponível para receber atualizações remotas.
5. A função `ArduinoOTA.handle()` verifica solicitações de atualização durante o funcionamento.

### Funções utilizadas

| Função | Responsabilidade |
|---|---|
| `configurarOTA()` | Configura Wi-Fi e inicializa o serviço OTA. |
| `ArduinoOTA.begin()` | Inicializa o serviço de atualização. |
| `ArduinoOTA.handle()` | Verifica solicitações de atualização. |
| `ArduinoOTA.setHostname()` | Define o nome de identificação do dispositivo. |
| `ArduinoOTA.setPassword()` | Configura autenticação para atualizações. |

Caso a conexão Wi-Fi falhe, o controle infravermelho continua funcionando normalmente.

---

## Estados do Sistema

O programa utiliza variáveis booleanas para representar os estados estimados da televisão.

```cpp
bool tvLigada = false;
bool tvMutada = false;
```

### Funcionamento

| Variável | Significado |
|---|---|
| `tvLigada` | Indica o estado estimado de energia da televisão. |
| `tvMutada` | Indica se o áudio está estimado como silenciado. |

A alternância é realizada pelo operador lógico NOT:

```cpp
tvMutada = !tvMutada;
```

> Os estados são estimados pelo ESP32 após o envio dos comandos. O código atual não recebe confirmação da televisão sobre a execução dessas ações.

---

## Regras de Negócio

| ID | Regra | Descrição |
|---|---|---|
| RN01 | Controle de energia | O botão Power deverá alternar entre ligar e desligar a televisão. |
| RN02 | Controle de áudio | O botão MUTE deverá alternar entre áudio ativado e silenciado. |
| RN03 | Ajuste automático | O volume deverá aumentar quando o ruído ultrapassar 85 dB durante a reprodução de vídeos. |
| RN04 | Reprodução | O ajuste automático deverá ocorrer somente durante a reprodução de vídeos. |
| RN05 | Gradualidade | O aumento automático do volume deverá ocorrer gradualmente. |
| RN06 | Conectividade | A perda de conexão Wi-Fi não deverá interromper o controle infravermelho. |

---

## Requisitos Funcionais

| ID | Descrição |
|---|---|
| RF01 | Permitir aumentar e diminuir o volume por meio de botões. |
| RF02 | Permitir silenciar e reativar o áudio por meio de um botão. |
| RF03 | Acender um LED quando o nível de ruído ultrapassar o limite estabelecido. |
| RF04 | Acender um LED quando a televisão estiver silenciada. |
| RF05 | Detectar quando um vídeo estiver em reprodução. |
| RF06 | Exibir volume e pico de ruído no display LCD. |
| RF07 | Ajustar automaticamente o volume conforme o nível de ruído. |
| RF08 | Registrar os picos de ruído em um banco de dados na nuvem. |
| RF09 | Enviar dados de volume e ruído para a AWS. |
| RF10 | Alternar entre as entradas da televisão por meio de um botão. |
| RF11 | Ligar e desligar a televisão por meio de um botão. |

---

## Requisitos Não Funcionais

| ID | Descrição |
|---|---|
| RNF01 | Responder aos comandos em menos de 2 segundos em 95% dos casos. |
| RNF02 | Utilizar criptografia TLS para proteger os dados transmitidos. |
| RNF03 | Comunicar-se com a televisão por meio de infravermelho. |
| RNF04 | Apresentar uma interface simples e intuitiva. |
| RNF05 | Monitorar continuamente o nível de ruído durante a operação. |

---

## Histórias de Usuário

**HU01 – Controle de volume**

Como professor, quero aumentar e diminuir o volume da televisão por meio de botões, para controlar o áudio facilmente durante as aulas.

**HU02 – Silenciamento**

Como professor, quero silenciar e reativar o áudio por meio de um botão, para interromper rapidamente o som quando necessário.

**HU03 – Monitoramento de ruído**

Como professor, quero monitorar o nível de ruído da sala, para identificar quando o barulho estiver prejudicando a reprodução do conteúdo.

**HU04 – Ajuste automático**

Como professor, quero que o sistema aumente automaticamente o volume quando o ruído ultrapassar o limite estabelecido durante a reprodução de vídeos, para manter a compreensão do conteúdo.

**HU05 – Controle de entradas**

Como professor, quero alternar entre as entradas da televisão por meio de um botão, para selecionar facilmente o dispositivo utilizado na aula.

**HU06 – Monitoramento na AWS**

Como professor, quero que os dados de volume e os picos de ruído sejam enviados para a AWS, para manter um histórico das condições sonoras da sala.

---

## Próximos Passos

### Controle da televisão

- [x] Criar função de envio infravermelho.
- [x] Implementar funções dos cinco botões.
- [x] Implementar debounce.
- [x] Criar estados estimados de energia e MUTE.
- [ ] Validar os códigos NEC na televisão.
- [ ] Padronizar os pinos dos dois códigos.
- [ ] Implementar o acionamento do LED no código OTA.
- [ ] Validar todas as funções de controle.

### Conectividade

- [x] Implementar conexão Wi-Fi.
- [x] Configurar hostname OTA.
- [x] Implementar atualização remota.
- [x] Configurar autenticação OTA.
- [ ] Validar atualizações pela rede Wi-Fi.
- [ ] Proteger as credenciais de acesso.

### Monitoramento de ruído

- [ ] Configurar sensor MAX9814.
- [ ] Implementar leitura do ruído ambiente.
- [ ] Calibrar o limite de 85 dB.
- [ ] Implementar identificação de vídeo em reprodução.
- [ ] Implementar ajuste automático de volume.

### Interface e armazenamento

- [ ] Integrar display LCD 20x4.
- [ ] Implementar indicadores visuais.
- [ ] Configurar AWS IoT Core.
- [ ] Implementar comunicação MQTT.
- [ ] Integrar armazenamento no DynamoDB.

### Entrega

- [ ] Montar hardware completo.
- [ ] Realizar testes de integração.
- [ ] Validar os requisitos funcionais e não funcionais.
- [ ] Documentar os resultados dos testes.
- [ ] Finalizar a documentação do projeto.

---

## Licença

Projeto acadêmico desenvolvido para fins educacionais no SENAI.
