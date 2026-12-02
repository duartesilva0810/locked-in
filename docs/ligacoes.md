# Ligações do hardware

Placa: **ESP32 DevKit** (38 ou 30 pinos). Todos os GND ligam ao GND do ESP32.

| Componente | Pino do componente | Ligar a (ESP32) | Notas |
|---|---|---|---|
| HC-SR04 | VCC | **5V / VIN** | O sensor precisa de 5 V |
| HC-SR04 | TRIG | GPIO 5 | |
| HC-SR04 | ECHO | GPIO 18 **através de divisor de tensão** | O ECHO dá 5 V e o ESP32 só aguenta 3,3 V |
| HC-SR04 | GND | GND | |
| LDR | perna 1 | 3V3 | |
| LDR | perna 2 | GPIO 34 **e** resistência de 10 kΩ para GND | Divisor de tensão: mais luz → valor mais alto |
| OLED SSD1306 (I2C) | VCC | 3V3 | |
| OLED SSD1306 (I2C) | GND | GND | |
| OLED SSD1306 (I2C) | SDA | GPIO 21 | |
| OLED SSD1306 (I2C) | SCL | GPIO 22 | |
| Buzzer ativo | + (perna longa) | GPIO 25 | |
| Buzzer ativo | − | GND | |
| Botão "+ TEMPO" | um lado | GPIO 32 | Outro lado ao GND (pull-up interno) |
| Botão "INICIAR / PAUSA" | um lado | GPIO 33 | Outro lado ao GND (pull-up interno) |

## Divisor de tensão para o ECHO do HC-SR04

```
ECHO (5 V) ──[ 1 kΩ ]──┬── GPIO 18
                       │
                    [ 2 kΩ ]
                       │
                      GND
```

Com 1 kΩ + 2 kΩ, o GPIO 18 recebe cerca de 3,3 V. Também serve 1 kΩ + 1,8 kΩ ou 10 kΩ + 20 kΩ.

## Divisor de tensão do LDR

```
3V3 ──[ LDR ]──┬── GPIO 34
               │
           [ 10 kΩ ]
               │
              GND
```

Se ligares ao contrário (LDR ao GND), põe `LUZ_INVERTIDA true` em `parametros.h`.

## Porquê estes pinos

- **GPIO 34** pertence ao ADC1, que continua a funcionar com o Wi-Fi ligado (os pinos do ADC2 deixam de ler quando o Wi-Fi está ativo).
- **GPIO 21/22** são os pinos I2C por defeito do ESP32.
- **GPIO 32/33** têm pull-up interno, por isso os botões não precisam de resistências.
- Se o vosso LCD for de 16x2 com módulo I2C em vez de OLED, os pinos SDA/SCL são os mesmos, mas é preciso trocar a biblioteca do display (`LiquidCrystal_I2C`).
