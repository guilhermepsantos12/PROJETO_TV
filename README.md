# ControleInteligenteTV

Sistema de controle inteligente para televisões de salas de aula, desenvolvido com **ESP32-S3**, sensores e display LCD. Permite controlar as funções da televisão, monitorar o nível de ruído ambiente e ajustar automaticamente o volume durante a reprodução de vídeos, proporcionando mais praticidade e eficiência nas aulas.

```cpp
Autores: 
  Daniel Dos Santos Costa;
  Felipe Garcez Zigon;
  Guilherme Pereira Neves dos Santos;
  Gustavo Rosa Viana;
  Mariana de Oliveira Carneiro;
  Murilo Soares Fernandes.
```
## Funcionalidades

- **Controle de volume:** aumentar e diminuir o volume por meio de botões.
- **Mute:** silenciar a televisão com um botão.
- **Controle de energia:** ligar e desligar a televisão.
- **Alternância de entradas:** trocar entre as entradas da televisão.
- **Monitoramento de ruído:** identificar o nível de ruído ambiente da sala.
- **Ajuste automático:** aumentar gradualmente o volume quando o ruído ultrapassar 85 dB durante a reprodução de vídeos.
- **Buzzer:** avisa quando o ruído atinge um nível potencialmente perigoso para a saúde.
- **Indicadores visuais:** utilizar LEDs para sinalizar excesso de ruído e televisão silenciada.
- **Display LCD:** apresentar o volume atual, o pico de ruído e alterações no volume.
- **Integração AWS:** enviar dados de volume e picos de ruído para a nuvem.

---

## Tecnologias Utilizadas

| Tecnologia | Função |
|---|---|
| ESP32-S3 | Microcontrolador principal |
| C/C++ | Linguagem de programação |
| Sensor infravermelho | Comunicação com a televisão |
| MAX9814 | Captação de áudio e monitoramento de ruído |
| Buzzer MH-FMD | Captação de ruído alto |
| LCD 20x4 | Exibição de informações |
| LEDs | Sinalização visual |
| Botões | Interação com o usuário |
| AWS | Armazenamento e gerenciamento de dados |

---

## Componentes de Hardware

- 1 microcontrolador Espressif ESP32-S3;
- 1 LED físico;
- 5 botões;
- 1 sensor amplificador MAX9814;
- 1 Buzzer MH-FMD;
- 1 display LCD 20x4;
- 1 protoboard grande;
- 1 televisão LG Smart 4K de 75 polegadas.

---

## Regras de Negócio

- O volume deverá aumentar automaticamente quando o ruído ultrapassar 85 dB durante a reprodução de um vídeo.
- O ajuste automático deverá ocorrer somente enquanto houver um vídeo em reprodução.
- O volume deverá aumentar gradualmente, evitando alterações bruscas.
- O sistema deverá registrar os picos de ruído na AWS.
- Caso a conexão com a AWS seja interrompida, as funcionalidades locais deverão continuar operando normalmente.

---

## Requisitos Não Funcionais

- Resposta aos comandos em menos de 2 segundos em 95% dos casos.
- Utilização de criptografia TLS para maior segurança dos dados.
- Comunicação com a televisão por meio de infravermelho.
- Interface simples e intuitiva.
- Monitoramento contínuo do nível de ruído durante a operação.

---

## Público-Alvo

Professores e alunos do SENAI, especialmente usuários das salas 9 e 10 da unidade SENAI Paulo Antônio Skaf.

---

## Objetivo

Facilitar o controle da televisão em sala de aula, reduzindo o tempo gasto com comandos manuais e proporcionando maior praticidade, organização e dinamismo durante as atividades.
