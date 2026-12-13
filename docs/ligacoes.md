# Ligações do hardware

Placa: **ESP32-C6-DevKitM-1**. Todos os GND ligam ao GND da placa.

**Cores dos fios:** vermelho = alimentação (3V3 ou 5V) · preto = GND · amarelo = sinal (ligação a um pino GPIO).

| Componente | Pino do componente | Ligar a (ESP32-C6) | Fio | Notas |
|---|---|---|---|---|
| OLED SSD1306 (I2C) | VCC | 3V3 | vermelho | |
| OLED SSD1306 (I2C) | GND | GND | preto | |
| OLED SSD1306 (I2C) | SDA | **GPIO 23** | amarelo | |
| OLED SSD1306 (I2C) | SCL | **GPIO 22** | amarelo | |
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

```
ECHO (5 V) ──[ 1 kΩ ]──┬── GPIO 20
                       │
                    [ 2 kΩ ]
                       │
                      GND
```

Com 1 kΩ + 2 kΩ, o GPIO 20 recebe cerca de 3,3 V. Também serve 10 kΩ + 20 kΩ, ou duas de 1 kΩ em série no lugar da de 2 kΩ.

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
- O display usa I2C nos GPIO 23 (SDA) e 22 (SCL), definidos em `parametros.h`.
