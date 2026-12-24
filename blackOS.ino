// blackOS v0.1 - boot
// Simulado no Wokwi: ESP32 DevKit v4 + ILI9341 240x320 (SPI) + buzzer
// Pinos: CS 27, DC 26, RST 25, SCK 18, MOSI 23 | touch SDA 21, SCL 22 | buzzer 4

#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>

Adafruit_ILI9341 tft(27, 26, 25);   // CS, DC, RST
#define SPEAKER 4

const int WORD_X = 36;
const int WORD_Y = 110;
const int CELL = 24;
const int LETRAS = 7;
const char *WORD = "blackOS";

// 1.0 = ritmo original | 1.5 = 50% mais rapido
const float VELOCIDADE = 1.5f;
const int PAUSA_MS = 25;

// Saria's Song - trecho (primeira parte, para de proposito)
// tempos originais; a velocidade final sai de VELOCIDADE
struct Nota { int freq; int ms; };
const Nota SARIA[] = {
  {698, 150}, {880, 150}, {988, 150},              // F5 A5 B5
  {698, 150}, {880, 150}, {988, 150},              // F5 A5 B5
  {698, 150}, {880, 150}, {988, 150},              // F5 A5 B5
  {1319, 150}, {1175, 150}, {988, 150},            // E6 D6 B5
  {1047, 150}, {988, 150}, {784, 150}, {659, 150}, // C6 B5 G5 E5
  {587, 150}, {659, 150}, {784, 150}, {659, 300}   // D5 E5 G5 E5
};
const int SARIA_N = sizeof(SARIA) / sizeof(SARIA[0]);

void letra(int i, int dy) {
  tft.setTextSize(4);
  tft.setTextColor(ILI9341_WHITE);
  tft.setCursor(WORD_X + i * CELL, WORD_Y + dy);
  tft.print(WORD[i]);
}

void tocaSaria() {
  int pausa = (int)(PAUSA_MS / VELOCIDADE);
  for (int i = 0; i < SARIA_N; i++) {
    int k = i % LETRAS;                // letra que sobe agora (b,l,a,c,k,O,S,...)
    int x = WORD_X + k * CELL;
    int ms = (int)(SARIA[i].ms / VELOCIDADE);
    tft.fillRect(x, WORD_Y - 14, CELL, 50, ILI9341_BLACK);
    letra(k, -12);
    tone(SPEAKER, SARIA[i].freq, ms);
    delay(ms);
    tft.fillRect(x, WORD_Y - 14, CELL, 50, ILI9341_BLACK);
    letra(k, 0);
    delay(pausa);
  }
  noTone(SPEAKER);
}

void setup() {
  pinMode(SPEAKER, OUTPUT);
  tft.begin();
  tft.setRotation(0);
  tft.fillScreen(ILI9341_BLACK);
  delay(300);

  // 1) digita em silencio
  for (int i = 0; i < LETRAS; i++) {
    letra(i, 0);
    delay(150);
  }
  delay(200);

  // 2) pulso da palavra
  tft.fillRect(5, 100, 230, 52, ILI9341_BLACK);
  tft.setTextSize(5);
  tft.setTextColor(ILI9341_WHITE);
  tft.setCursor(15, 106);
  tft.print(WORD);
  delay(130);
  tft.fillRect(5, 100, 230, 52, ILI9341_BLACK);
  for (int i = 0; i < LETRAS; i++) letra(i, 0);
  delay(120);

  // 3) Saria's Song: cada nota levanta uma letra
  tocaSaria();
}

int ang = 0;

void loop() {
  tft.fillCircle(120, 184, 27, ILI9341_BLACK);
  tft.drawCircle(120, 184, 24, ILI9341_DARKGREY);
  for (int k = 0; k < 12; k++) {
    float a = (ang - k * 9) * DEG_TO_RAD;
    int x = 120 + (int)(cos(a) * 24);
    int y = 184 + (int)(sin(a) * 24);
    int v = 255 - k * 18;
    tft.fillCircle(x, y, 2, tft.color565(v, v, v));
  }
  ang = (ang + 12) % 360;
  delay(35);
}