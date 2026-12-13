// =============================================================
//  Locked In - Parametros ajustaveis
//  Altera estes valores para calibrar o sistema ao teu espaco.
// =============================================================
#pragma once

// ---------- Pinos (ESP32-C6-DevKitM-1) ----------
// Evitar: GPIO 4, 5, 8, 9, 15 (arranque / LED RGB), 12 e 13 (USB), 16 e 17 (porta serie)
#define PIN_TRIG          21   // HC-SR04 TRIG
#define PIN_ECHO          20   // HC-SR04 ECHO (usar divisor de tensao 5V -> 3,3V!)
#define PIN_LDR           2    // LDR (entrada analogica ADC1)
#define PIN_BUZZER        19   // Buzzer ativo
#define PIN_BTN_TEMPO     18   // Botao "+ TEMPO"  (para o GND, usa pull-up interno)
#define PIN_BTN_INICIAR   14   // Botao "INICIAR / PAUSA" (para o GND, usa pull-up interno)
// LCD 16x2 (modo 4 bits). RW do LCD liga ao GND.
#define LCD_RS            23
#define LCD_E             22
#define LCD_D4            3
#define LCD_D5            0
#define LCD_D6            1
#define LCD_D7            6

// ---------- Display ----------
#define LCD_COLUNAS       16
#define LCD_LINHAS        2
#define LCD_ATUALIZAR_MS  250   // de quanto em quanto tempo o LCD e redesenhado

// ---------- Presenca (sensor ultrassonico) ----------
#define PRESENCA_MAX_CM          70     // ate esta distancia o utilizador esta "presente"
#define TOLERANCIA_AUSENCIA_MS   5000   // tempo fora antes de contar como interrupcao
#define LEITURA_DIST_MS          100    // intervalo entre leituras de distancia

// ---------- Luz (LDR) ----------
#define LUZ_MIN_PCT              35     // abaixo disto mostra "Luz insuficiente"
#define LUZ_INVERTIDA            false  // true se o LDR estiver ligado ao GND (mais luz = valor mais baixo)
#define LEITURA_LUZ_MS           250    // intervalo entre leituras de luz

// ---------- Temporizador ----------
#define TEMPO_FOCO_INICIAL_MIN   25     // duracao de uma sessao (Pomodoro)
#define PASSO_TEMPO_MIN          5      // quanto o botao "+ TEMPO" adiciona
#define TEMPO_FOCO_MAX_MIN       90     // depois disto volta ao passo minimo
#define PRESSAO_LONGA_MS         1500   // manter INICIAR premido = reiniciar sessao

// ---------- Buzzer ----------
#define BUZZER_ATIVO             true   // false para desligar todos os sons
#define BIP_AUSENCIA_INTERVALO_MS 2000  // de quanto em quanto tempo apita enquanto estas fora

// ---------- Comunicacao (ThingSpeak) ----------
#define ENVIO_INTERVALO_MS       20000  // o plano gratuito do ThingSpeak aceita 1 envio / 15 s
#define WIFI_RETRY_MS            10000  // intervalo entre tentativas de religar ao Wi-Fi
