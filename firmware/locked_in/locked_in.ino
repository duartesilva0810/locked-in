/*
  =============================================================
   Locked In - Assistente Fisico de Foco e Estudo
  =============================================================
   Autores : Duarte Lopes da Silva, Tomas Domingues Fernandes
   Versao  : 1.1.0
   Placa   : ESP32-C6-DevKitM-1 (Arduino core para ESP32, versao 3.x)
             No Arduino IDE: "ESP32C6 Dev Module"

   O que faz:
   - Mede a presenca do utilizador na secretaria (HC-SR04).
   - Mede a luminosidade da secretaria (LDR).
   - Conta o tempo de foco e mostra-o num display OLED, com avisos
     ("Volta a sentar-te!", "Luz insuficiente").
   - Apita (buzzer) quando o utilizador sai antes do fim da sessao.
   - Envia os dados por Wi-Fi para o ThingSpeak, onde sao vistos
     em graficos no computador.

   Bibliotecas (Gestor de Bibliotecas do Arduino IDE):
   - Adafruit SSD1306
   - Adafruit GFX Library
  =============================================================
*/

#include <WiFi.h>
#include <HTTPClient.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#include "parametros.h"
#include "config.h"   // copia config.example.h para config.h e preenche

// -------------------------------------------------------------
//  Estados da sessao de estudo
// -------------------------------------------------------------
enum class Estado : uint8_t {
  PARADO = 0,      // a espera que o utilizador carregue em INICIAR
  FOCO = 1,        // a contar tempo, utilizador presente
  AUSENTE = 2,     // utilizador saiu antes do fim -> tempo parado + alerta
  PAUSA = 3,       // pausa manual (botao)
  CONCLUIDO = 4    // sessao terminada
};

// -------------------------------------------------------------
//  Variaveis globais
// -------------------------------------------------------------
Adafruit_SSD1306 display(OLED_LARGURA, OLED_ALTURA, &Wire, -1);
bool displayOk = false;

Estado estado = Estado::PARADO;

// Temporizador
uint32_t duracaoSessaoMs = (uint32_t)TEMPO_FOCO_INICIAL_MIN * 60000UL;
uint32_t estudadoSessaoMs = 0;   // tempo de foco efetivo na sessao atual
uint32_t estudadoTotalMs = 0;    // tempo de foco desde que o ESP32 ligou
uint16_t interrupcoesSessao = 0;
uint16_t sessoesConcluidas = 0;
uint32_t ultimoTick = 0;

// Presenca
float distanciaCm = 999.0f;
bool presente = false;
uint32_t ultimaVezPresente = 0;
float bufferDist[5] = {999, 999, 999, 999, 999};
uint8_t idxDist = 0;

// Luz
uint8_t luzPct = 0;
bool luzInsuficiente = false;

// Buzzer (nao bloqueante)
uint32_t buzzerDesligarEm = 0;
uint32_t ultimoBipAusencia = 0;

// Botoes
struct Botao {
  uint8_t pino;
  bool estadoEstavel;       // true = solto (pull-up)
  bool ultimaLeitura;
  uint32_t ultimaMudanca;
  uint32_t premidoDesde;
  bool longoTratado;
};
Botao btnTempo   = {PIN_BTN_TEMPO,   true, true, 0, 0, false};
Botao btnIniciar = {PIN_BTN_INICIAR, true, true, 0, 0, false};

// Temporizacoes
uint32_t ultimaLeituraDist = 0;
uint32_t ultimaLeituraLuz = 0;
uint32_t ultimoEnvio = 0;
uint32_t ultimaTentativaWifi = 0;
uint32_t ultimoDesenho = 0;

// =============================================================
//  Buzzer
// =============================================================
void bip(uint16_t duracaoMs) {
  if (!BUZZER_ATIVO) return;
  digitalWrite(PIN_BUZZER, HIGH);
  buzzerDesligarEm = millis() + duracaoMs;
}

void atualizarBuzzer() {
  if (buzzerDesligarEm != 0 && (int32_t)(millis() - buzzerDesligarEm) >= 0) {
    digitalWrite(PIN_BUZZER, LOW);
    buzzerDesligarEm = 0;
  }
}

// =============================================================
//  Sensor ultrassonico (presenca)
// =============================================================
float lerDistanciaCm() {
  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);

  // Timeout de 25 ms (~4 m). Sem eco = ninguem a frente do sensor.
  uint32_t duracao = pulseIn(PIN_ECHO, HIGH, 25000UL);
  if (duracao == 0) return 999.0f;
  return duracao * 0.0343f / 2.0f;
}

float mediana5(const float *v) {
  float a[5];
  memcpy(a, v, sizeof(a));
  for (uint8_t i = 1; i < 5; i++) {          // insertion sort
    float x = a[i];
    int8_t j = i - 1;
    while (j >= 0 && a[j] > x) { a[j + 1] = a[j]; j--; }
    a[j + 1] = x;
  }
  return a[2];
}

void atualizarPresenca() {
  bufferDist[idxDist] = lerDistanciaCm();
  idxDist = (idxDist + 1) % 5;
  distanciaCm = mediana5(bufferDist);        // mediana elimina leituras falsas

  if (distanciaCm <= PRESENCA_MAX_CM) {
    presente = true;
    ultimaVezPresente = millis();
  } else if (millis() - ultimaVezPresente > TOLERANCIA_AUSENCIA_MS) {
    presente = false;
  }
}

// =============================================================
//  LDR (luminosidade)
// =============================================================
void atualizarLuz() {
  uint32_t soma = 0;
  for (uint8_t i = 0; i < 8; i++) soma += analogRead(PIN_LDR);
  uint16_t bruto = soma / 8;                 // 0..4095
  if (LUZ_INVERTIDA) bruto = 4095 - bruto;
  luzPct = (uint8_t)((bruto * 100UL) / 4095UL);
  luzInsuficiente = luzPct < LUZ_MIN_PCT;
}

// =============================================================
//  Botoes
// =============================================================
// Devolve: 0 = nada, 1 = pressao curta (ao soltar), 2 = pressao longa
uint8_t lerBotao(Botao &b) {
  bool leitura = digitalRead(b.pino);
  uint32_t agora = millis();
  uint8_t evento = 0;

  if (leitura != b.ultimaLeitura) {
    b.ultimaMudanca = agora;
    b.ultimaLeitura = leitura;
  }

  if (agora - b.ultimaMudanca > 30 && leitura != b.estadoEstavel) {  // debounce 30 ms
    b.estadoEstavel = leitura;
    if (!leitura) {                 // acabou de ser premido
      b.premidoDesde = agora;
      b.longoTratado = false;
    } else if (!b.longoTratado) {   // acabou de ser solto
      evento = 1;
    }
  }

  if (!b.estadoEstavel && !b.longoTratado && agora - b.premidoDesde > PRESSAO_LONGA_MS) {
    b.longoTratado = true;
    evento = 2;
  }
  return evento;
}

void reiniciarSessao() {
  estado = Estado::PARADO;
  estudadoSessaoMs = 0;
  interrupcoesSessao = 0;
}

void tratarBotoes() {
  uint8_t eTempo = lerBotao(btnTempo);
  uint8_t eIniciar = lerBotao(btnIniciar);

  // "+ TEMPO": so ajusta antes de comecar (ou depois de acabar)
  if (eTempo == 1 && (estado == Estado::PARADO || estado == Estado::CONCLUIDO)) {
    uint32_t minutos = duracaoSessaoMs / 60000UL + PASSO_TEMPO_MIN;
    if (minutos > TEMPO_FOCO_MAX_MIN) minutos = PASSO_TEMPO_MIN;
    duracaoSessaoMs = minutos * 60000UL;
    if (estado == Estado::CONCLUIDO) reiniciarSessao();
    bip(30);
  }

  // "INICIAR / PAUSA"
  if (eIniciar == 2) {               // pressao longa -> reiniciar
    reiniciarSessao();
    bip(300);
  } else if (eIniciar == 1) {
    switch (estado) {
      case Estado::PARADO:
      case Estado::CONCLUIDO:
        if (estado == Estado::CONCLUIDO) reiniciarSessao();
        estado = Estado::FOCO;
        ultimaVezPresente = millis(); // da tempo para se sentar
        bip(80);
        break;
      case Estado::FOCO:
      case Estado::AUSENTE:
        estado = Estado::PAUSA;
        bip(80);
        break;
      case Estado::PAUSA:
        estado = Estado::FOCO;
        ultimaVezPresente = millis();
        bip(80);
        break;
    }
  }
}

// =============================================================
//  Logica do temporizador
// =============================================================
void atualizarTemporizador() {
  uint32_t agora = millis();
  uint32_t dt = agora - ultimoTick;
  ultimoTick = agora;

  switch (estado) {
    case Estado::FOCO:
      if (!presente) {
        estado = Estado::AUSENTE;
        interrupcoesSessao++;
        ultimoBipAusencia = agora;
        bip(400);
        Serial.println(F("[evento] utilizador saiu da secretaria"));
        break;
      }
      estudadoSessaoMs += dt;
      estudadoTotalMs += dt;
      if (estudadoSessaoMs >= duracaoSessaoMs) {
        estudadoSessaoMs = duracaoSessaoMs;
        estado = Estado::CONCLUIDO;
        sessoesConcluidas++;
        bip(1000);
        Serial.println(F("[evento] sessao concluida"));
      }
      break;

    case Estado::AUSENTE:
      if (presente) {
        estado = Estado::FOCO;
        Serial.println(F("[evento] utilizador voltou"));
      } else if (agora - ultimoBipAusencia > BIP_AUSENCIA_INTERVALO_MS) {
        ultimoBipAusencia = agora;
        bip(150);
      }
      break;

    default:
      break;
  }
}

// =============================================================
//  Display
// =============================================================
const char *mensagemEstado() {
  switch (estado) {
    case Estado::PARADO:    return "Carrega em INICIAR";
    case Estado::AUSENTE:   return "Volta a sentar-te!";
    case Estado::PAUSA:     return "Em pausa";
    case Estado::CONCLUIDO: return "Sessao concluida!";
    case Estado::FOCO:
    default:
      return luzInsuficiente ? "Luz insuficiente!" : "Foco total";
  }
}

void desenharDisplay() {
  if (!displayOk) return;

  uint32_t restanteMs = duracaoSessaoMs - estudadoSessaoMs;
  uint32_t restanteS = (restanteMs + 999) / 1000;
  char tempo[8];
  snprintf(tempo, sizeof(tempo), "%02lu:%02lu",
           (unsigned long)(restanteS / 60), (unsigned long)(restanteS % 60));

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  // Cabecalho
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print(F("LOCKED IN"));
  display.setCursor(98, 0);
  display.print(WiFi.status() == WL_CONNECTED ? F("WiFi") : F("----"));
  display.drawFastHLine(0, 10, OLED_LARGURA, SSD1306_WHITE);

  // Tempo restante
  display.setTextSize(3);
  display.setCursor(19, 15);
  display.print(tempo);

  // Mensagem / aviso
  display.setTextSize(1);
  display.setCursor(0, 41);
  display.print(mensagemEstado());

  // Rodape com os dois fenomenos medidos
  display.setCursor(0, 54);
  if (distanciaCm >= 999.0f) display.print(F("Dist: --  "));
  else { display.print(F("Dist:")); display.print((int)distanciaCm); display.print(F("cm ")); }
  display.setCursor(72, 54);
  display.print(F("Luz:"));
  display.print(luzPct);
  display.print('%');

  display.display();
}

// =============================================================
//  Wi-Fi e envio para o ThingSpeak
// =============================================================
void ligarWifi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print(F("[wifi] a ligar a "));
  Serial.println(WIFI_SSID);
}

void manterWifi() {
  if (WiFi.status() == WL_CONNECTED) return;
  if (millis() - ultimaTentativaWifi < WIFI_RETRY_MS) return;
  ultimaTentativaWifi = millis();
  Serial.println(F("[wifi] sem ligacao, a tentar novamente..."));
  WiFi.disconnect();
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
}

void enviarDados() {
  if (strlen(THINGSPEAK_API_KEY) == 0) return;
  if (WiFi.status() != WL_CONNECTED) return;

  // Campos do canal ThingSpeak (ver README):
  // 1 presenca | 2 luz % | 3 distancia cm | 4 min estudados (sessao)
  // 5 interrupcoes (sessao) | 6 estado | 7 min estudados (total) | 8 sessoes concluidas
  char url[320];
  snprintf(url, sizeof(url),
           "http://api.thingspeak.com/update?api_key=%s"
           "&field1=%d&field2=%u&field3=%.1f&field4=%.2f"
           "&field5=%u&field6=%u&field7=%.2f&field8=%u",
           THINGSPEAK_API_KEY,
           presente ? 1 : 0,
           luzPct,
           distanciaCm >= 999.0f ? 0.0f : distanciaCm,
           estudadoSessaoMs / 60000.0f,
           interrupcoesSessao,
           (unsigned)estado,
           estudadoTotalMs / 60000.0f,
           sessoesConcluidas);

  HTTPClient http;
  http.setTimeout(3000);
  http.begin(url);
  int codigo = http.GET();
  String resposta = http.getString();
  http.end();

  if (codigo == 200 && resposta != "0") {
    Serial.print(F("[thingspeak] enviado, entrada #"));
    Serial.println(resposta);
  } else {
    Serial.print(F("[thingspeak] falhou, codigo "));
    Serial.println(codigo);
  }
}

// =============================================================
//  Setup e loop
// =============================================================
void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println(F("\n=== Locked In v1.1.0 ==="));

  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);
  pinMode(PIN_BTN_TEMPO, INPUT_PULLUP);
  pinMode(PIN_BTN_INICIAR, INPUT_PULLUP);
  analogReadResolution(12);   // 0..4095 (atenuacao por defeito: gama completa 0-3,3 V)

  Wire.begin(PIN_SDA, PIN_SCL);
  displayOk = display.begin(SSD1306_SWITCHCAPVCC, OLED_ENDERECO);
  if (!displayOk) {
    Serial.println(F("[display] SSD1306 nao encontrado - verifica as ligacoes/endereco"));
  } else {
    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);
    display.setTextSize(2);
    display.setCursor(10, 20);
    display.print(F("LOCKED IN"));
    display.display();
  }

  ligarWifi();
  ultimoTick = millis();
  bip(100);
}

void loop() {
  uint32_t agora = millis();

  tratarBotoes();

  if (agora - ultimaLeituraDist >= LEITURA_DIST_MS) {
    ultimaLeituraDist = agora;
    atualizarPresenca();
  }
  if (agora - ultimaLeituraLuz >= LEITURA_LUZ_MS) {
    ultimaLeituraLuz = agora;
    atualizarLuz();
  }

  atualizarTemporizador();
  atualizarBuzzer();

  if (agora - ultimoDesenho >= 200) {
    ultimoDesenho = agora;
    desenharDisplay();
  }

  manterWifi();
  if (agora - ultimoEnvio >= ENVIO_INTERVALO_MS) {
    ultimoEnvio = agora;
    Serial.printf("[dados] presente=%d dist=%.1fcm luz=%u%% estudado=%.1fmin interrupcoes=%u\n",
                  presente, distanciaCm, luzPct, estudadoSessaoMs / 60000.0f, interrupcoesSessao);
    enviarDados();
  }
}
