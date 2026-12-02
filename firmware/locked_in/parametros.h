// =============================================================
//  Locked In - Parametros ajustaveis
//  Altera estes valores para calibrar o sistema ao teu espaco.
// =============================================================
#pragma once

// ---------- Pinos (ESP32 DevKit) ----------
#define PIN_TRIG          5    // HC-SR04 TRIG
#define PIN_ECHO          18   // HC-SR04 ECHO (usar divisor de tensao 5V -> 3,3V!)
#define PIN_LDR           34   // LDR (pino ADC1, funciona com o Wi-Fi ligado)
#define PIN_BUZZER        25   // Buzzer ativo
#define PIN_BTN_TEMPO     32   // Botao "+ TEMPO"  (para o GND, usa pull-up interno)
#define PIN_BTN_INICIAR   33   // Botao "INICIAR / PAUSA" (para o GND, usa pull-up interno)
// Display OLED SSD1306 I2C: SDA = GPIO21, SCL = GPIO22 (pinos I2C por defeito)

// ---------- Display ----------
#define OLED_LARGURA      128
#define OLED_ALTURA       64
#define OLED_ENDERECO     0x3C  // alguns modulos usam 0x3D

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
