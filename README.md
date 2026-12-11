# ControleInteligenteTV

Sistema de controle inteligente para televisões de salas de aula, desenvolvido utilizando **ESP32-S3 e linguagem C/C++**. Permite controlar as principais funções da televisão por botões físicos e comunicação infravermelha, monitorar o ruído ambiente por meio de um sensor e armazenar os picos registrados na nuvem. Também possibilita atualizações remotas do firmware por Wi-Fi utilizando OTA.

```cpp
Autores: Daniel dos Santos Costa, Felipe Garcez Zigon,
         Guilherme Pereira Neves dos Santos, Gustavo Rosa Viana,
         Mariana de Oliveira Carneiro, Murilo Soares Fernandes.
```

> **Hardware:** ESP32-S3 · Televisão LG Smart 4K 75"
> **Linguagem:** C/C++ · Framework Arduino
> **Comunicação:** Infravermelho (NEC), Wi-Fi e MQTT
> **Armazenamento:** AWS DynamoDB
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
- [Monitoramento de Ruído](#monitoramento-de-ruído)
- [Atualização OTA](#atualização-ota)
- [Integração com AWS e DynamoDB](#integração-com-aws-e-dynamodb)
- [AWS IoT Core - MQTT Test Client](#aws-iot-core---mqtt-test-client)
- [Estados do Sistema](#estados-do-sistema)
- [Regras de Negócio](#regras-de-negócio)
- [Requisitos Funcionais](#requisitos-funcionais)
- [Requisitos Não Funcionais](#requisitos-não-funcionais)
- [Histórias de Usuário](#histórias-de-usuário)
- [Passos do Código](#passos-do-código)
- [Licença](#licença)

---

## Objetivo

Facilitar o controle das televisões utilizadas nas salas de aula do SENAI, substituindo a necessidade de utilizar um controle remoto convencional por um sistema baseado em ESP32-S3.

O dispositivo permite ligar e desligar a televisão, controlar o volume, silenciar o áudio e alternar entre entradas por meio de botões físicos.

Além disso, o projeto realiza o monitoramento do ruído ambiente, permite o desenvolvimento de mecanismos de ajuste automático de volume e integra os dados coletados a serviços da AWS para armazenamento e visualização.

---

## Funcionalidades

- **Power:** liga e desliga a televisão.
- **Volume +:** aumenta o volume.
- **Volume -:** diminui o volume.
- **Mute:** silencia e reativa o áudio.
- **Entradas:** alterna entre as entradas da televisão.
- **LED indicador:** sinaliza estados específicos do sistema.
- **Debounce:** evita leituras duplicadas dos botões.
- **Wi-Fi:** conecta o ESP32 à rede configurada.
- **OTA:** permite atualizar o firmware remotamente.
- **Sensor MAX9814:** realiza a captação do som ambiente.
- **Cálculo RMS:** calcula a variação do sinal captado pelo microfone.
- **Monitoramento de ruído:** estima o nível de ruído em decibéis.
- **Display LCD 20x4:** apresenta informações sobre o ruído e a atividade sonora.
- **Buzzer:** emite alertas sonoros quando os limites configurados são ultrapassados.
- **AWS IoT Core:** permite a comunicação dos dispositivos por MQTT.
- **AWS MQTT Test Client:** permite acompanhar e testar as mensagens publicadas pelo ESP32.
- **DynamoDB:** armazena os registros dos picos de ruído.
- **Monitor Serial:** apresenta informações sobre leituras, comandos, conexão e atualizações.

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
| LiquidCrystal_I2C | Controle do display LCD. |
| math.h | Operações matemáticas para o cálculo RMS e decibéis. |
| MQTT | Comunicação entre dispositivos e serviços. |
| AWS IoT Core | Gerenciamento da comunicação MQTT na nuvem. |
| AWS MQTT Test Client | Teste e visualização de mensagens MQTT. |
| Amazon DynamoDB | Armazenamento dos registros de ruído. |
| PlatformIO | Gerenciamento e compilação do projeto. |
| Git e GitHub | Controle de versão e armazenamento do código. |

---

## Hardware

![Circuito do projeto Tinkercad](docs/tinkercad.png)

### Componentes

| Componente | Quantidade |
|---|---:|
| ESP32-S3 | 1 |
| Emissor infravermelho | 12 |
| Botões físicos | 5 |
| LED indicador | 1 |
| Sensor MAX9814 | 1 |
| Display LCD 20x4 com I2C | 1 |
| Buzzer | 1 |
| Protoboard grande | 3 |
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
| Sensor MAX9814 | 4 (código do sensor) |
| Buzzer | 18 |
| LCD SDA/SCL | Conforme a configuração da placa |

> **Atenção:** os códigos apresentam diferenças nos pinos do emissor infravermelho e do botão Power. É necessário padronizar essas configurações antes da montagem definitiva. O GPIO 146 também precisa ser conferido, pois pode ser uma declaração incorreta. Os pinos do sensor, buzzer e LED devem ser compatibilizados com os demais módulos antes da montagem final.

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
    marcoschwartz/LiquidCrystal_I2C
```

A biblioteca IRremote é responsável pelo envio dos comandos infravermelhos.

A LiquidCrystal_I2C controla o display. As bibliotecas WiFi, ESPmDNS, WiFiUDP e ArduinoOTA fazem parte do ambiente ESP32 Arduino.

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

## Monitoramento de Ruído

O monitoramento do ambiente é realizado pelo sensor **MAX9814**, responsável por captar os sinais sonoros e fornecer leituras para o ESP32-S3.

### Cálculo RMS

O programa utiliza o cálculo RMS (Root Mean Square) para determinar a variação do sinal captado pelo microfone.

A partir desse valor, é realizada uma estimativa do nível de ruído em decibéis.

```cpp
float calcularDecibeis(float rms) {

    float decibeis = 20.0 * log10(rms) + 42.0;

    return constrain(decibeis, 30.0, 115.0);
}
```

O cálculo apresentado depende de calibração para representar corretamente os níveis reais de pressão sonora.

### Detecção de atividade sonora

O sistema utiliza o valor RMS para identificar a presença de atividade sonora no ambiente.

```cpp
bool audioAtivo = false;
const float LIMITE_RMS_AUDIO = 8.0;
const unsigned long TEMPO_SEM_AUDIO = 5000;
```

A atividade sonora permanece identificada por até cinco segundos após a última leitura acima do limite configurado.

Essa identificação representa a presença de som no ambiente, não a confirmação de reprodução de vídeo pela televisão.

### Limites de alerta

| Limite | Indicação |
|---|---|
| Até 85 dB | Estado normal. |
| Acima de 85 dB | LED azul. |
| Acima de 100 dB | LED vermelho e acionamento do buzzer. |

Os limites são valores de referência configurados no programa e dependem da calibração do sensor.

### Display LCD

O display LCD 20x4 apresenta as informações coletadas pelo sensor:

| Linha | Informação |
|---|---|
| 0 | Valor RMS e atividade sonora. |
| 1 | Estimativa de decibéis. |
| 2 | Barra visual do nível de ruído. |
| 3 | Estado do ruído. |

O display permite acompanhar as leituras e identificar visualmente quando os limites configurados são ultrapassados.

---

## Atualização OTA

O projeto utiliza a biblioteca **ArduinoOTA** para permitir atualizações remotas do firmware por meio da rede Wi-Fi.

### Configurações

```cpp
const char* ssid = "SEU_WIFI";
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

Caso a conexão Wi-Fi falhe, o controle local pode continuar funcionando normalmente.

---

## Integração com AWS e DynamoDB

O projeto utiliza serviços da **Amazon Web Services (AWS)** para possibilitar a comunicação e o armazenamento dos dados coletados pelo sistema.

O AWS IoT Core pode atuar como intermediário da comunicação MQTT entre os dispositivos e os serviços responsáveis pelo processamento das informações.

### Comunicação MQTT

O protocolo MQTT permite o envio de mensagens contendo informações sobre o monitoramento do ambiente.

Os dados são organizados em estruturas JSON, facilitando sua interpretação e utilização por outros sistemas, como a IHM.

### AWS IoT Core - MQTT Test Client

O **MQTT Test Client**, disponível no AWS IoT Core, é utilizado para acompanhar e verificar as mensagens publicadas pelo ESP32.

Por meio dele, é possível realizar a inscrição em um tópico MQTT e visualizar as mensagens recebidas em tempo real, permitindo verificar se a comunicação entre o dispositivo e a AWS está funcionando corretamente.

### Tópico utilizado

```text
sala/10/nivel
```

A comunicação observada utiliza QoS 0 (Quality of Service 0), no qual as mensagens são enviadas sem confirmação de entrega pelo protocolo MQTT.

### Exemplo de mensagem recebida

```json
{
    "dispositivo": "esp32-tv-sala-pub",
    "sala_id": "sala-10",
    "seq": 27,
    "decibeis": 76.9,
    "decibeis_medio": 86.8,
    "decibeis_pico": 95.2,
    "rms": 55,
    "status_ruido": "alto",
    "rssi": -63,
    "timestamp": 1796989896
}
```

### Informações transmitidas

| Campo | Descrição |
|---|---|
| `dispositivo` | Identificação do ESP32 responsável pelo envio. |
| `sala_id` | Identificação da sala monitorada. |
| `seq` | Número sequencial da mensagem. |
| `decibeis` | Valor atual estimado do ruído. |
| `decibeis_medio` | Média dos níveis de ruído. |
| `decibeis_pico` | Maior nível de ruído registrado. |
| `rms` | Valor calculado a partir do sinal do microfone. |
| `status_ruido` | Classificação do nível de ruído. |
| `rssi` | Intensidade do sinal Wi-Fi recebido pelo ESP32. |
| `timestamp` | Registro temporal da mensagem. |

### Visualização no AWS Test Client

![Mensagens MQTT recebidas no AWS IoT Core Test Client](docs/aws.png)

A imagem apresenta uma mensagem publicada pelo ESP32 no tópico `sala/10/nivel`, contendo informações sobre o ruído ambiente, identificação do dispositivo, dados da sala e intensidade do sinal Wi-Fi.

O Test Client permite verificar o conteúdo das mensagens e acompanhar a comunicação MQTT sem a necessidade de utilizar o Monitor Serial.

### Armazenamento no DynamoDB

O **Amazon DynamoDB** é utilizado para armazenar os registros dos picos de ruído identificados na sala.

A tabela criada para essa finalidade possui o nome `picos_sala`.

Cada registro apresenta os seguintes campos:

| Campo | Tipo | Descrição |
|---|---|---|
| `sala_id` | String | Identificação da sala monitorada. |
| `ts_ms` | Número | Registro de data e hora em timestamp, em milissegundos. |
| `data_hora` | String | Data e hora do registro. |
| `pico_db` | Número | Valor do pico de ruído registrado em decibéis. |

### Visualização dos registros

![Registro do DynamoDB](docs/dynamoDB.png)

### Exemplo de registro

```json
{
    "sala_id": "sala-10",
    "ts_ms": 1796836174529,
    "data_hora": "2026-12-09T17:09:34.529Z",
    "pico_db": 103.4
}
```

A estrutura permite manter um histórico dos picos registrados, possibilitando consultas posteriores e utilização dos dados em gráficos e painéis de monitoramento.

---

## Estados do Sistema

O programa utiliza variáveis booleanas para representar os estados estimados da televisão e a atividade sonora do ambiente.

```cpp
bool tvLigada = false;
bool tvMutada = false;
bool audioAtivo = false;
```

### Funcionamento

| Variável | Significado |
|---|---|
| `tvLigada` | Indica o estado estimado de energia da televisão. |
| `tvMutada` | Indica se o áudio está estimado como silenciado. |
| `audioAtivo` | Indica a presença estimada de atividade sonora no ambiente. |

A alternância de estados pode ser realizada pelo operador lógico NOT:

```cpp
tvMutada = !tvMutada;
```

> Os estados da televisão são estimados pelo ESP32 após o envio dos comandos. O código não recebe confirmação direta da televisão sobre a execução dessas ações.

---

## Regras de Negócio

![Regras de Negócio](docs/RN.png)

---

## Requisitos Funcionais

![Requisitos Funcionais](docs/RF.png)

---

## Requisitos Não Funcionais

![Requisitos Não Funcionais](docs/RNF.png)

---

## Histórias de Usuário

![Histórias de Usuário](docs/HU.png)

---

## Passos do Código

### Controle da televisão

- [x] Criar função de envio infravermelho.
- [x] Implementar funções dos cinco botões.
- [x] Implementar debounce.
- [x] Criar estados estimados de energia e MUTE.
- [x] Padronizar os pinos dos dois códigos.
- [x] Implementar e validar o acionamento do LED.
- [x] Validar todas as funções de controle.

### Conectividade

- [x] Implementar conexão Wi-Fi.
- [x] Configurar hostname OTA.
- [x] Implementar atualização remota.
- [x] Configurar autenticação OTA.
- [x] Validar atualizações pela rede Wi-Fi.
- [x] Proteger as credenciais de acesso.

### Monitoramento de ruído

- [x] Configurar sensor MAX9814.
- [x] Implementar leitura do ruído ambiente.
- [x] Calibrar a medição de decibéis.
- [x] Implementar identificação de atividade sonora.
- [x] Implementar e validar o ajuste automático de volume.

### Interface e armazenamento

- [x] Integrar display LCD 20x4.
- [x] Implementar indicadores visuais.
- [x] Configurar AWS IoT Core.
- [x] Implementar comunicação MQTT.
- [x] Testar recebimento de mensagens pelo AWS MQTT Test Client.
- [x] Configurar armazenamento no DynamoDB.
- [x] Criar tabela para armazenamento dos picos de ruído.
- [x] Verificar os registros armazenados.

### Entrega

- [x] Finalizar a montagem do hardware completo.
- [x] Realizar os testes de integração.
- [x] Validar os requisitos funcionais e não funcionais.
- [x] Documentar os resultados dos testes.
- [x] Finalizar a documentação do projeto.

---

## Licença

Projeto acadêmico desenvolvido para fins educacionais no SENAI.
