// blackOS v0.2 - boot + tela de bloqueio
// Wokwi: ESP32 DevKit v4 + ILI9341 240x320 (SPI) + touch FT6206 (I2C) + buzzer
// Pinos: CS 27, DC 26, RST 25, SCK 18, MOSI 23 | touch SDA 21, SCL 22 | buzzer 4
// Libs: Adafruit GFX, Adafruit ILI9341, Adafruit BusIO, Adafruit FT6206

#include <SPI.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <Adafruit_FT6206.h>

Adafruit_ILI9341 tft(27, 26, 25);   // CS, DC, RST
Adafruit_FT6206 ts;                 // touch capacitivo (I2C)
#define SPEAKER 4

// se o swipe nao funcionar, alterna estes dois
const bool TOUCH_INVERT_X = false;
const bool TOUCH_INVERT_Y = false;

const int WORD_X = 36;
const int WORD_Y = 110;
const int CELL = 24;
const int LETRAS = 7;
const char *WORD = "blackOS";

// 1.0 = ritmo original | 1.5 = 50% mais rapido
const float VELOCIDADE = 1.5f;
const int PAUSA_MS = 25;

// Saria's Song - trecho (primeira parte, para de proposito)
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

// ---------------- relogio ----------------
const int FUSO_HORAS = -3;   // Brasil (Wokwi compila em UTC)
int hora, minuto, seg, dia, mes, ano;
unsigned long ultimoTick = 0;
int ultHora = -1, ultMin = -1, ultDia = -1;

const char *DOW[7] = {"DOM", "SEG", "TER", "QUA", "QUI", "SEX", "SAB"};
const char *MES_EN[12] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                          "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};

enum Tela { TELA_BLOQUEIO, TELA_HOME };
Tela tela = TELA_BLOQUEIO;
bool temTouch = false;

// ---------------- utils ----------------
int diasNoMes(int m, int a) {
  static const int dm[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  if (m == 1 && ((a % 4 == 0 && a % 100 != 0) || a % 400 == 0)) return 29;
  return dm[m];
}

void adicionaDia(int delta) {
  if (delta > 0) {
    dia++;
    if (dia > diasNoMes(mes, ano)) {
      dia = 1; mes++;
      if (mes > 11) { mes = 0; ano++; }
    }
  } else if (delta < 0) {
    dia--;
    if (dia < 1) {
      mes--;
      if (mes < 0) { mes = 11; ano--; }
      dia = diasNoMes(mes, ano);
    }
  }
}

int diaSemana() {
  static const int t[] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
  int y = ano, m = mes + 1;
  if (m < 3) y--;
  return (y + y / 4 - y / 100 + y / 400 + t[m - 1] + dia) % 7;
}

void iniciaRelogio() {
  char mesEn[4] = {0};
  sscanf(__DATE__, "%3s %d %d", mesEn, &dia, &ano);
  mes = 0;
  for (int i = 0; i < 12; i++) if (strcmp(mesEn, MES_EN[i]) == 0) mes = i;
  sscanf(__TIME__, "%d:%d:%d", &hora, &minuto, &seg);
  hora += FUSO_HORAS;
  if (hora < 0) { hora += 24; adicionaDia(-1); }
  if (hora >= 24) { hora -= 24; adicionaDia(1); }
  ultimoTick = millis();
}

void avancaRelogio() {
  unsigned long agora = millis();
  while (agora - ultimoTick >= 1000UL) {
    ultimoTick += 1000UL;
    seg++;
    if (seg >= 60) {
      seg = 0; minuto++;
      if (minuto >= 60) {
        minuto = 0; hora++;
        if (hora >= 24) { hora = 0; adicionaDia(1); }
      }
    }
  }
}

// ---------------- boot ----------------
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

void anelCarregando(unsigned long duracao) {
  unsigned long t0 = millis();
  int ang = 0;
  while (millis() - t0 < duracao) {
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
}

// ---------------- tela de bloqueio ----------------
void desenhaDataLock() {
  char b[16];
  snprintf(b, sizeof(b), "%s %02d", DOW[diaSemana()], dia);
  int w = strlen(b) * 12;
  tft.setTextSize(2);
  tft.setTextColor(ILI9341_WHITE, ILI9341_BLACK);
  tft.setCursor(240 - 16 - w, 20);
  tft.print(b);
}

void desenhaHoraLock() {
  char b[6];
  snprintf(b, sizeof(b), "%02d:%02d", hora, minuto);
  tft.setTextSize(7);
  tft.setTextColor(ILI9341_WHITE, ILI9341_BLACK);
  tft.setCursor(15, 46);
  tft.print(b);
}

void desenhaClima() {
  // sol com raios
  const int sx = 34, sy = 128, sr = 7;
  tft.drawCircle(sx, sy, sr, ILI9341_WHITE);
  for (int i = 0; i < 8; i++) {
    float a = i * 45 * DEG_TO_RAD;
    tft.drawLine(sx + (int)(cos(a) * 10), sy + (int)(sin(a) * 10),
                 sx + (int)(cos(a) * 13), sy + (int)(sin(a) * 13), ILI9341_WHITE);
  }
  // nuvem por cima
  tft.fillCircle(30, 147, 8, ILI9341_WHITE);
  tft.fillCircle(44, 145, 10, ILI9341_WHITE);
  tft.fillRect(22, 147, 32, 8, ILI9341_WHITE);
  // temperatura (valor fixo: Wokwi nao tem sensor)
  tft.setTextSize(3);
  tft.setTextColor(ILI9341_WHITE, ILI9341_BLACK);
  tft.setCursor(76, 126);
  tft.print(27);
  tft.drawCircle(76 + 2 * 18 + 5, 132, 3, ILI9341_WHITE);  // grau
}

void desenhaBpm() {
  tft.setTextSize(2);
  tft.setTextColor(ILI9341_WHITE, ILI9341_BLACK);
  tft.setCursor(18, 170);
  tft.print("68 BPM, 2 MIN AGO");

  // grade + rotulos (grafico decorativo: sem sensor de batimento)
  uint16_t grade = tft.color565(45, 45, 45);
  for (int x = 64; x <= 208; x += 24) tft.drawLine(x, 194, x, 236, grade);
  for (int y = 194; y <= 236; y += 14) tft.drawLine(64, y, 208, y, grade);
  tft.setTextSize(1);
  tft.setTextColor(tft.color565(140, 140, 140), ILI9341_BLACK);
  tft.setCursor(36, 190); tft.print("102");
  tft.setCursor(42, 228); tft.print("52");
  tft.setCursor(64, 240); tft.print("12AM   6AM   12PM   6PM");

  // batimentos (curva decorativa)
  static const int ECG[25] = {0, 1, -2, 0, 1, 0, -18, 12, -6, 2, 0, 1, -1,
                              0, -14, 10, -4, 1, 0, -1, 1, -10, 7, -2, 0};
  int px = 64, py = 214 - ECG[0];
  for (int i = 1; i < 25; i++) {
    int x = 64 + i * 6;
    int y = 214 - ECG[i];
    tft.drawLine(px, py, x, y, ILI9341_WHITE);
    px = x; py = y;
  }
}

void desenhaWidgets() {
  uint16_t fundo = tft.color565(28, 28, 28);
  const int wy = 274;

  // 1) clima (nuvem)
  tft.fillCircle(52, wy, 24, fundo);
  tft.fillCircle(46, wy - 4, 6, ILI9341_WHITE);
  tft.fillCircle(54, wy - 6, 8, ILI9341_WHITE);
  tft.fillRect(42, wy - 2, 20, 6, ILI9341_WHITE);

  // 2) AQI 32
  tft.fillCircle(120, wy, 24, fundo);
  tft.drawCircle(120, wy, 19, ILI9341_WHITE);
  tft.drawCircle(120, wy, 18, ILI9341_WHITE);
  tft.setTextSize(2);
  tft.setTextColor(ILI9341_WHITE, fundo);
  tft.setCursor(108, wy - 10);
  tft.print("32");
  tft.setTextSize(1);
  tft.setTextColor(ILI9341_WHITE, fundo);
  tft.setCursor(111, wy + 8);
  tft.print("AQI");

  // 3) corredor (atividade)
  tft.fillCircle(188, wy, 24, fundo);
  tft.fillCircle(191, wy - 13, 4, ILI9341_WHITE);            // cabeca
  tft.drawLine(190, wy - 9, 186, wy + 3, ILI9341_WHITE);     // tronco
  tft.drawLine(189, wy - 9, 185, wy + 3, ILI9341_WHITE);
  tft.drawLine(188, wy - 6, 178, wy - 2, ILI9341_WHITE);     // braco tras
  tft.drawLine(189, wy - 6, 199, wy - 10, ILI9341_WHITE);    // braco frente
  tft.drawLine(186, wy + 3, 194, wy + 10, ILI9341_WHITE);    // perna frente
  tft.drawLine(194, wy + 10, 195, wy + 16, ILI9341_WHITE);
  tft.drawLine(185, wy + 3, 178, wy + 10, ILI9341_WHITE);    // perna tras
}

void desenhaHint() {
  const char *h = "DESLIZE PARA CIMA";
  int w = strlen(h) * 6;
  tft.setTextSize(1);
  tft.setTextColor(tft.color565(120, 120, 120), ILI9341_BLACK);
  tft.setCursor((240 - w) / 2, 304);
  tft.print(h);
}

void desenhaTelaBloqueio() {
  tft.fillScreen(ILI9341_BLACK);
  desenhaDataLock();
  desenhaHoraLock();
  desenhaClima();
  desenhaBpm();
  desenhaWidgets();
  desenhaHint();
  ultHora = hora; ultMin = minuto; ultDia = dia;
}

// ---------------- home (esboco v0.3) ----------------
void desenhaHoraHome() {
  char b[6];
  snprintf(b, sizeof(b), "%02d:%02d", hora, minuto);
  tft.setTextSize(3);
  tft.setTextColor(ILI9341_WHITE, ILI9341_BLACK);
  tft.setCursor(18, 22);
  tft.print(b);
}

void desenhaDataHome() {
  char b[16];
  snprintf(b, sizeof(b), "%s %02d", DOW[diaSemana()], dia);
  int w = strlen(b) * 12;
  tft.setTextSize(2);
  tft.setTextColor(ILI9341_WHITE, ILI9341_BLACK);
  tft.setCursor(240 - 16 - w, 26);
  tft.print(b);
}

void desenhaHome() {
  tft.fillScreen(ILI9341_BLACK);
  desenhaHoraHome();
  desenhaDataHome();
  tft.setTextSize(4);
  tft.setTextColor(ILI9341_WHITE);
  tft.setCursor(36, 118);
  tft.print("blackOS");
  tft.setTextSize(1);
  tft.setTextColor(tft.color565(130, 130, 130));
  tft.setCursor((240 - 18 * 6) / 2, 160);
  tft.print("home v0.3 em breve");
  tft.drawRoundRect(60, 236, 120, 40, 10, ILI9341_WHITE);
  tft.setTextSize(2);
  tft.setTextColor(ILI9341_WHITE, ILI9341_BLACK);
  tft.setCursor(84, 248);
  tft.print("TRANCA");
  ultHora = hora; ultMin = minuto; ultDia = dia;
}

// ---------------- toque ----------------
bool toqueAtual(int &x, int &y) {
  if (!temTouch) return false;
  if (!ts.touched()) return false;
  TS_Point p = ts.getPoint();
  if (p.z == 0) return false;
  x = p.x; y = p.y;
  if (TOUCH_INVERT_X) x = 239 - x;
  if (TOUCH_INVERT_Y) y = 319 - y;
  return true;
}

void redesenhaSeMudou() {
  if (hora == ultHora && minuto == ultMin && dia == ultDia) return;
  bool diaMudou = (dia != ultDia);
  ultHora = hora; ultMin = minuto; ultDia = dia;
  if (tela == TELA_BLOQUEIO) {
    desenhaHoraLock();
    if (diaMudou) desenhaDataLock();
  } else {
    desenhaHoraHome();
    if (diaMudou) desenhaDataHome();
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(SPEAKER, OUTPUT);
  tft.begin();
  tft.setRotation(0);
  tft.fillScreen(ILI9341_BLACK);

  Wire.begin(21, 22);
  temTouch = ts.begin(40);
  Serial.println(temTouch ? "touch ok" : "touch NAO encontrado (confira SDA 21 / SCL 22)");
  iniciaRelogio();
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

  // 4) anel de carregamento por 1,8s
  anelCarregando(1800);

  // 5) tela de bloqueio
  tela = TELA_BLOQUEIO;
  desenhaTelaBloqueio();
  Serial.println("blackOS v0.2: tela de bloqueio");
}

void loop() {
  avancaRelogio();
  redesenhaSeMudou();

  int x = 0, y = 0;
  bool tocando = toqueAtual(x, y);

  static bool dedo = false;
  static int yIni = 0, yFim = 0;

  if (tela == TELA_BLOQUEIO) {
    if (tocando) {
      if (!dedo) {
        dedo = true;
        yIni = y;
        Serial.printf("toque x=%d y=%d\n", x, y);
      }
      yFim = y;
    } else if (dedo) {
      dedo = false;
      Serial.printf("swipe y: %d -> %d\n", yIni, yFim);
      if (yIni - yFim >= 60) {   // deslizou pra cima
        tela = TELA_HOME;
        desenhaHome();
        Serial.println("desbloqueou");
      }
    }
  } else {
    if (tocando) {
      if (!dedo) dedo = true;
    } else if (dedo) {
      dedo = false;
      tela = TELA_BLOQUEIO;
      desenhaTelaBloqueio();
      Serial.println("trancou");
    }
  }

  delay(10);
}
