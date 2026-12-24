# blackOS

Mini-OS para relógio ESP32 — por enquanto simulado no Wokwi.

## Estado: v0.1 (boot)

- "blackOS" aparece letra por letra
- a palavra pulsa uma vez
- Saria's Song (trecho) toca no buzzer; cada nota levanta uma letra
- anel de carregamento girando (fim do boot)

## Hardware simulado

| Peça | Ligação |
|---|---|
| ESP32 DevKit v4 | placa |
| Display ILI9341 240x320 | CS 27, DC 26, RST 25, SCK 18, MOSI 23, VCC/LED 3V3, GND |
| Touch FT6206 (I2C) | SDA 21, SCL 22, VCC 3V3, GND |
| Buzzer | + 4, - GND |

## Rodar no Wokwi

1. Crie um projeto com ESP32 DevKit v4 + display ILI9341 touch + buzzer
2. Instale as bibliotecas: Adafruit GFX Library, Adafruit ILI9341, Adafruit BusIO
3. Cole `blackOS.ino` no `sketch.ino` e dê Play

## Ajustes rápidos

- Velocidade do som: `VELOCIDADE` em `blackOS.ino` (1.0 = original, 1.5 = 50% mais rápido)
- Hora do relógio (telas seguintes): ainda não existe no v0.1
