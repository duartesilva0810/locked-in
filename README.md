# Locked In – Assistente Físico de Foco e Estudo

**Autores:** Duarte Lopes da Silva (2025250849) · Tomás Domingues Fernandes (2025224624) – Turma PL2
**Versão:** 1.2.0 (dezembro de 2026) – ESP32-C6-DevKitM-1 com LCD 16x2
**Unidade curricular:** Projeto I (2026/2027)

## Descrição

O **Locked In** é um assistente de secretária baseado numa **ESP32-C6-DevKitM-1** que ajuda a manter o foco durante o estudo:

- **Presença (fenómeno 1):** um sensor ultrassónico **HC-SR04** mede a distância ao utilizador para saber se está sentado à secretária.
- **Luminosidade (fenómeno 2):** um **LDR** mede a luz do ambiente para avisar quando há pouca luz para estudar.
- **Informação textual:** um **LCD 16x2** mostra o tempo de foco restante e avisos como *"Volta a sentar!"* ou *"Luz insuficiente"*.
- **Alerta sonoro:** um **buzzer** apita quando o utilizador sai antes do fim da sessão.
- **Comunicação sem fios:** o ESP32 envia os dados por **Wi-Fi** para o **ThingSpeak**.
- **Informação gráfica:** no computador, os dados aparecem em gráficos em tempo real (ThingSpeak) e num histórico por dia (`tools/historico.py`).

### Como funciona uma sessão

1. Escolhe a duração com o botão **+ TEMPO** (de 5 em 5 minutos, por defeito começa em 25 min).
2. Carrega em **INICIAR**. O tempo só conta enquanto estás sentado.
3. Se saíres durante mais de 5 s, o tempo para, o display mostra *"Volta a sentar-te!"*, o buzzer apita e conta uma **interrupção**.
4. Quando voltas, o tempo continua. No fim, aparece *"Sessão concluída!"*.
5. **INICIAR** durante a sessão = pausa. **Manter INICIAR premido** = reiniciar.

## Estrutura do repositório

```
locked-in/
├── firmware/locked_in/
│   ├── locked_in.ino        # programa do ESP32
│   ├── parametros.h         # pinos e limiares ajustáveis
│   └── config.example.h     # modelo das credenciais (copiar para config.h)
├── tools/historico.py       # gráficos do histórico no computador
└── docs/ligacoes.md         # esquema de ligações
```

## Material

| Componente | Qtd. |
|---|---|
| ESP32-C6-DevKitM-1 | 1 |
| Sensor ultrassónico HC-SR04 | 1 |
| LDR + resistência 10 kΩ | 1 |
| LCD 16x2 (HD44780) + potenciómetro 10 kΩ + resistência 220 Ω | 1 |
| Buzzer ativo | 1 |
| Botões de pressão | 2 |
| Resistências 1 kΩ + 2 kΩ (divisor do ECHO) | 1+1 |
| Breadboard, jumpers (vermelho, preto e amarelo), cabo USB-C de dados | – |

As ligações estão em [`docs/ligacoes.md`](docs/ligacoes.md).

## Instalação

### 1. Arduino IDE

1. Instalar o [Arduino IDE 2](https://www.arduino.cc/en/software).
2. Em *File → Preferences → Additional boards manager URLs* adicionar:
   `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
3. Em *Boards Manager* instalar **esp32 by Espressif Systems**.
4. Em *Library Manager* instalar **LiquidCrystal** (by Arduino, Adafruit), se ainda não estiver instalada.

### 2. Credenciais

Na pasta `firmware/locked_in/`, copiar `config.example.h` para **`config.h`** e preencher:

```cpp
#define WIFI_SSID           "nome-da-rede"
#define WIFI_PASSWORD       "password-da-rede"
#define THINGSPEAK_API_KEY  "WRITE_API_KEY_DO_CANAL"
```

O `config.h` está no `.gitignore`, por isso as passwords não vão para o GitHub.

> **Nota:** a rede *eduroam* usa WPA2-Enterprise e não funciona com este código. Na faculdade, usem o hotspot do telemóvel.

### 3. ThingSpeak (gráficos)

1. Criar conta gratuita em [thingspeak.mathworks.com](https://thingspeak.mathworks.com).
2. *Channels → New Channel* com estes 8 campos:

| Campo | Nome | Valor |
|---|---|---|
| Field 1 | Presença | 1 = sentado, 0 = ausente |
| Field 2 | Luz (%) | 0–100 |
| Field 3 | Distância (cm) | distância medida |
| Field 4 | Minutos estudados (sessão) | tempo de foco na sessão atual |
| Field 5 | Interrupções (sessão) | saídas a meio da sessão |
| Field 6 | Estado | 0 parado, 1 foco, 2 ausente, 3 pausa, 4 concluído |
| Field 7 | Minutos estudados (total) | desde que o ESP32 ligou |
| Field 8 | Sessões concluídas | contador |

3. Copiar a **Write API Key** (separador *API Keys*) para o `config.h`.

### 4. Carregar o programa

1. Abrir `firmware/locked_in/locked_in.ino` no Arduino IDE.
2. Ligar o cabo à porta USB-C marcada **UART** e escolher a placa **ESP32C6 Dev Module** e a porta COM certa (é preciso o core esp32 versão 3.x). Se usarem a outra porta USB-C (USB nativo), ativar *Tools → USB CDC On Boot → Enabled* para ver o Serial Monitor.
3. Clicar em **Upload**. No *Serial Monitor* (115200 baud) aparecem as leituras e os envios.

## Utilização no computador

- **Tempo real:** abrir o canal no ThingSpeak (*Private View* ou *Public View*). Os gráficos atualizam a cada 20 s.
- **Histórico por dia:**

```bash
pip install requests matplotlib
python tools/historico.py --canal ID_DO_CANAL --dias 14
# canal privado: acrescentar --chave-leitura READ_API_KEY
```

Mostra os minutos de foco, as interrupções e a luz média de cada dia.

## Parâmetros

Todos em `firmware/locked_in/parametros.h`:

| Parâmetro | Por defeito | Para que serve |
|---|---|---|
| `PRESENCA_MAX_CM` | 70 | Distância máxima para considerar o utilizador presente |
| `TOLERANCIA_AUSENCIA_MS` | 5000 | Tempo fora antes de contar uma interrupção |
| `LUZ_MIN_PCT` | 35 | Abaixo disto aparece "Luz insuficiente!" |
| `LUZ_INVERTIDA` | false | Pôr `true` se o LDR estiver ligado ao GND |
| `TEMPO_FOCO_INICIAL_MIN` | 25 | Duração inicial da sessão |
| `PASSO_TEMPO_MIN` / `TEMPO_FOCO_MAX_MIN` | 5 / 90 | Ajuste com o botão + TEMPO |
| `BUZZER_ATIVO` | true | Desliga todos os sons |
| `ENVIO_INTERVALO_MS` | 20000 | Intervalo entre envios (mínimo 15 s no ThingSpeak gratuito) |

**Calibração:** ver no *Serial Monitor* os valores de distância e luz com a pessoa sentada / de pé e com a luz acesa / apagada, e ajustar `PRESENCA_MAX_CM` e `LUZ_MIN_PCT`.

## Resolução de problemas

| Problema | Causa provável |
|---|---|
| LCD aceso mas sem letras | Ajustar o contraste (potenciómetro no V0), ou ligar o V0 ao GND |
| LCD com quadrados ou letras estranhas | Confirmar RS, E e D4–D7; o RW tem de estar no GND |
| Distância sempre `--` | ECHO/TRIG trocados ou sensor sem 5 V |
| Luz sempre 0 % ou 100 % | Falta a resistência de 10 kΩ ou LDR invertido |
| "----" no canto do display | Wi-Fi errado no `config.h` ou rede eduroam |
| `[thingspeak] falhou` | API key errada ou envios com menos de 15 s de intervalo |

## Licença

Projeto académico – Universidade de Coimbra, 2026/2027.
