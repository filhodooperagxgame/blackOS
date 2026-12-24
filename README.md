# blackOS

Mini-OS para relógio ESP32 — por enquanto simulado no Wokwi.

## Estado: v0.2 (boot + tela de bloqueio)

- "blackOS" aparece letra por letra
- a palavra pulsa uma vez
- Saria's Song (trecho) toca no buzzer; cada nota levanta uma letra
- anel de carregamento girando (1,8 s)
- tela de bloqueio: data, hora grande, clima, BPM com gráfico e 3 widgets
- deslizar o dedo pra cima desbloqueia; tocar na home tranca de novo

## Hardware simulado

| Peça | Ligação |
|---|---|
| ESP32 DevKit v4 | placa |
| Display ILI9341 240x320 | CS 27, DC 26, RST 25, SCK 18, MOSI 23, VCC/LED 3V3, GND |
| Touch FT6206 (I2C) | SDA 21, SCL 22, VCC 3V3, GND |
| Buzzer | + 4, - GND |

## Rodar no Wokwi

1. Crie um projeto com ESP32 DevKit v4 + display ILI9341 touch + buzzer
2. Instale as bibliotecas: Adafruit GFX Library, Adafruit ILI9341, Adafruit BusIO, Adafruit FT6206 Library
3. Cole `blackOS.ino` no `sketch.ino` e dê Play

## Ajustes rápidos

- Velocidade do som: `VELOCIDADE` em `blackOS.ino` (1.0 = original, 1.5 = 50% mais rápido)
- Fuso do relógio: `FUSO_HORAS` (padrão -3, Brasil); a hora inicial vem do `__TIME__` da compilação
- Fonte: `FreeSansBold*` da Adafruit GFX (`<Fonts/FreeSansBoldXXpt7b.h>`); dá pra trocar por `FreeSans`, `FreeMono`, `Org_01`, `Picopixel` etc.
- Swipe não responde: tente `TOUCH_INVERT_X` / `TOUCH_INVERT_Y` como `true`
- Clima (27°) e BPM (68) são valores fixos de vitrine: não há sensores no Wokwi
