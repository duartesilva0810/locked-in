# Ligações do hardware

Placa: **ESP32-C6-DevKitM-1** com **LCD 16x2** (16 pinos). Todos os GND ligam ao GND da placa (pino marcado **G**).

**Cores dos fios:** vermelho = alimentação (3V3 ou 5V) · preto = GND · amarelo = sinal (ligação a um pino GPIO).

| Componente | Pino do componente | Ligar a (ESP32-C6) | Fio | Notas |
|---|---|---|---|---|
| LCD 16x2 | 1 VSS | GND | preto | |
| LCD 16x2 | 2 VDD | **5V** | vermelho | |
| LCD 16x2 | 3 V0 | GND (ou potenciómetro de 10 kΩ) | preto | Contraste |
| LCD 16x2 | 4 RS | **GPIO 23** | amarelo | |
| LCD 16x2 | 5 RW | GND | preto | Só escrita: o LCD nunca envia 5 V à placa |
| LCD 16x2 | 6 E | **GPIO 22** | amarelo | |
| LCD 16x2 | 7–10 D0–D3 | nada | — | Modo de 4 bits |
| LCD 16x2 | 11 D4 | **GPIO 3** | amarelo | |
| LCD 16x2 | 12 D5 | **GPIO 0** | amarelo | |
| LCD 16x2 | 13 D6 | **GPIO 1** | amarelo | |
| LCD 16x2 | 14 D7 | **GPIO 6** | amarelo | |
| LCD 16x2 | 15 A | 5V através de 220 Ω | vermelho | Luz de fundo |
| LCD 16x2 | 16 K | GND | preto | |
| LDR | perna 1 | 3V3 | vermelho | |
| LDR | perna 2 | **GPIO 2** **e** resistência de 10 kΩ para GND | amarelo | Divisor de tensão: mais luz → valor mais alto |
| HC-SR04 | VCC | **5V** | vermelho | O sensor precisa de 5 V |
| HC-SR04 | GND | GND | preto | |
| HC-SR04 | TRIG | **GPIO 21** | amarelo | |
| HC-SR04 | ECHO | **GPIO 20** através de divisor de tensão | amarelo | O ECHO dá 5 V e a placa só aguenta 3,3 V |
| Buzzer ativo | + (perna longa) | **GPIO 19** | amarelo | |
| Buzzer ativo | − | GND | preto | |
| Botão "+ TEMPO" | um lado / outro | **GPIO 18** / GND | amarelo / preto | Pull-up interno |
| Botão "INICIAR / PAUSA" | um lado / outro | **GPIO 14** / GND | amarelo / preto | Pull-up interno |

## Divisor de tensão para o ECHO do HC-SR04

A resistência de baixo tem de ter cerca do dobro da de cima. Com resistências de 10 kΩ:

```
ECHO (5 V) ──[ 10 kΩ ]──┬── GPIO 20
                        │
                    [ 10 kΩ ]
                        │
                    [ 10 kΩ ]   (duas em série = 20 kΩ)
                        │
                       GND
```

O GPIO 20 recebe cerca de 3,3 V. Também serve 1 kΩ + 2 kΩ, 4,7 kΩ + 10 kΩ ou 2,2 kΩ + 4,7 kΩ.

## Divisor de tensão do LDR

```
3V3 ──[ LDR ]──┬── GPIO 2
               │
           [ 10 kΩ ]
               │
              GND
```

Se ligares ao contrário (LDR ao GND), põe `LUZ_INVERTIDA true` em `parametros.h`.

## Porquê estes pinos

- **GPIO 2** é uma entrada analógica (ADC1), que funciona com o Wi-Fi ligado.
- Os pinos usados não interferem com o arranque nem com o USB. Evitar: GPIO 4, 5, 9 e 15 (pinos de arranque), 8 (LED RGB e arranque), 12 e 13 (USB) e 16 e 17 (porta série TX/RX).
- Todos os GPIO têm pull-up interno, por isso os botões não precisam de resistências.
- O LCD funciona a 5 V, mas como o RW está no GND só recebe sinais da placa; os 3,3 V da ESP32-C6 chegam para o LCD os ler.
