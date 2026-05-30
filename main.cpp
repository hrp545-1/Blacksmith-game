#include <Arduino.h>

//  TFT pins
#define TFT_CS   A0
#define TFT_RST  A1
#define TFT_DC   A2
#define TFT_MOSI A3
#define TFT_SCK  A4

// Buttons
#define BTN_A D10
#define BTN_B D11

// TFT size
#define TFT_W 240
#define TFT_H 320

// Colors
#define BLACK  0x0000
#define WHITE  0xFFFF
#define RED    0xF800
#define GREEN  0x07E0
#define BLUE   0x001F
#define YELLOW 0xFFE0
#define CYAN   0x07FF
#define GRAY   0x8410
#define ORANGE 0xFD20
#define BROWN  0xA145
#define DARK   0x18C3

enum State {
  MENU,
  INFO,
  GAME,
  WIN,
  LOSE
};

State state = MENU;

int heatV = 40;
int progV = 0;
int timingV = 0;
int timingDir = 1;
int comboV = 0;

int lastA = HIGH;
int lastB = HIGH;

unsigned long lastFrame = 0;
unsigned long lastHit = 0;
unsigned long lastCool = 0;

// FAST SOFTWARE SPI

void spi_write(uint8_t d) {
  for (int i = 0; i < 8; i++) {
    digitalWrite(TFT_SCK, LOW);
    digitalWrite(TFT_MOSI, (d & 0x80) ? HIGH : LOW);
    digitalWrite(TFT_SCK, HIGH);
    d <<= 1;
  }
}

void tft_cmd(uint8_t c) {
  digitalWrite(TFT_DC, LOW);
  digitalWrite(TFT_CS, LOW);
  spi_write(c);
  digitalWrite(TFT_CS, HIGH);
}

void tft_data(uint8_t d) {
  digitalWrite(TFT_DC, HIGH);
  digitalWrite(TFT_CS, LOW);
  spi_write(d);
  digitalWrite(TFT_CS, HIGH);
}

void tft_data16(uint16_t d) {
  tft_data(d >> 8);
  tft_data(d & 0xFF);
}

void tft_set_addr(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1) {
  tft_cmd(0x2A);
  tft_data16(x0);
  tft_data16(x1);

  tft_cmd(0x2B);
  tft_data16(y0);
  tft_data16(y1);

  tft_cmd(0x2C);
}

void tft_fill_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color) {
  if (w == 0 || h == 0) return;
  if (x >= TFT_W || y >= TFT_H) return;
  if (x + w > TFT_W) w = TFT_W - x;
  if (y + h > TFT_H) h = TFT_H - y;

  tft_set_addr(x, y, x + w - 1, y + h - 1);

  digitalWrite(TFT_DC, HIGH);
  digitalWrite(TFT_CS, LOW);

  for (uint32_t i = 0; i < (uint32_t)w * h; i++) {
    spi_write(color >> 8);
    spi_write(color & 0xFF);
  }

  digitalWrite(TFT_CS, HIGH);
}

void tft_fill(uint16_t color) {
  tft_fill_rect(0, 0, TFT_W, TFT_H, color);
}

// TFT INIT

void tft_init() {
  pinMode(TFT_CS, OUTPUT);
  pinMode(TFT_RST, OUTPUT);
  pinMode(TFT_DC, OUTPUT);
  pinMode(TFT_MOSI, OUTPUT);
  pinMode(TFT_SCK, OUTPUT);

  digitalWrite(TFT_CS, HIGH);
  digitalWrite(TFT_SCK, LOW);
  digitalWrite(TFT_MOSI, LOW);

  digitalWrite(TFT_RST, LOW);
  delay(50);
  digitalWrite(TFT_RST, HIGH);
  delay(120);

  tft_cmd(0x01);
  delay(150);

  tft_cmd(0x28);

  tft_cmd(0xCF); tft_data(0x00); tft_data(0xC1); tft_data(0x30);
  tft_cmd(0xED); tft_data(0x64); tft_data(0x03); tft_data(0x12); tft_data(0x81);
  tft_cmd(0xE8); tft_data(0x85); tft_data(0x00); tft_data(0x78);
  tft_cmd(0xCB); tft_data(0x39); tft_data(0x2C); tft_data(0x00); tft_data(0x34); tft_data(0x02);
  tft_cmd(0xF7); tft_data(0x20);
  tft_cmd(0xEA); tft_data(0x00); tft_data(0x00);
  tft_cmd(0xC0); tft_data(0x23);
  tft_cmd(0xC1); tft_data(0x10);
  tft_cmd(0xC5); tft_data(0x3E); tft_data(0x28);
  tft_cmd(0xC7); tft_data(0x86);
  tft_cmd(0x36); tft_data(0x48);
  tft_cmd(0x3A); tft_data(0x55);
  tft_cmd(0xB1); tft_data(0x00); tft_data(0x18);
  tft_cmd(0xB6); tft_data(0x08); tft_data(0x82); tft_data(0x27);

  tft_cmd(0x11);
  delay(120);

  tft_cmd(0x29);
  delay(20);
}

// Simple Font

const uint8_t *glyph(char c) {
  static const uint8_t sp[5] = {0,0,0,0,0};

  static const uint8_t A[5] = {2,5,7,5,5};
  static const uint8_t B[5] = {6,5,6,5,6};
  static const uint8_t C[5] = {3,4,4,4,3};
  static const uint8_t D[5] = {6,5,5,5,6};
  static const uint8_t E[5] = {7,4,6,4,7};
  static const uint8_t F[5] = {7,4,6,4,4};
  static const uint8_t G[5] = {3,4,5,5,3};
  static const uint8_t H[5] = {5,5,7,5,5};
  static const uint8_t I[5] = {7,2,2,2,7};
  static const uint8_t K[5] = {5,5,6,5,5};
  static const uint8_t L[5] = {4,4,4,4,7};
  static const uint8_t M[5] = {5,7,7,5,5};
  static const uint8_t N[5] = {5,7,7,7,5};
  static const uint8_t O[5] = {2,5,5,5,2};
  static const uint8_t P[5] = {6,5,6,4,4};
  static const uint8_t R[5] = {6,5,6,5,5};
  static const uint8_t S[5] = {3,4,2,1,6};
  static const uint8_t T[5] = {7,2,2,2,2};
  static const uint8_t U[5] = {5,5,5,5,7};
  static const uint8_t W[5] = {5,5,7,7,5};
  static const uint8_t Y[5] = {5,5,2,2,2};

  static const uint8_t n0[5] = {7,5,5,5,7};
  static const uint8_t n1[5] = {2,6,2,2,7};
  static const uint8_t n2[5] = {7,1,7,4,7};
  static const uint8_t n3[5] = {7,1,7,1,7};
  static const uint8_t n4[5] = {5,5,7,1,1};
  static const uint8_t n5[5] = {7,4,7,1,7};
  static const uint8_t n6[5] = {7,4,7,5,7};
  static const uint8_t n7[5] = {7,1,1,1,1};
  static const uint8_t n8[5] = {7,5,7,5,7};
  static const uint8_t n9[5] = {7,5,7,1,7};

  switch (c) {
    case 'A': return A; case 'B': return B; case 'C': return C;
    case 'D': return D; case 'E': return E; case 'F': return F;
    case 'G': return G; case 'H': return H; case 'I': return I;
    case 'K': return K; case 'L': return L; case 'M': return M;
    case 'N': return N; case 'O': return O; case 'P': return P;
    case 'R': return R; case 'S': return S; case 'T': return T;
    case 'U': return U; case 'W': return W; case 'Y': return Y;

    case '0': return n0; case '1': return n1; case '2': return n2;
    case '3': return n3; case '4': return n4; case '5': return n5;
    case '6': return n6; case '7': return n7; case '8': return n8;
    case '9': return n9;

    default: return sp;
  }
}

void draw_char(int x, int y, char c, uint16_t color, int scale) {
  const uint8_t *g = glyph(c);

  for (int row = 0; row < 5; row++) {
    for (int col = 0; col < 3; col++) {
      if (g[row] & (1 << (2 - col))) {
        tft_fill_rect(x + col * scale, y + row * scale, scale, scale, color);
      }
    }
  }
}

void draw_text(int x, int y, const char *s, uint16_t color, int scale) {
  while (*s) {
    draw_char(x, y, *s, color, scale);
    x += 4 * scale;
    s++;
  }
}

// Graphics

void draw_sword(int x, int y) {
  tft_fill_rect(x + 45, y + 5, 10, 110, WHITE);
  tft_fill_rect(x + 47, y - 5, 6, 15, CYAN);
  tft_fill_rect(x + 25, y + 115, 50, 8, YELLOW);
  tft_fill_rect(x + 43, y + 123, 14, 45, ORANGE);
  tft_fill_rect(x + 39, y + 165, 22, 12, YELLOW);
}

void draw_anvil(int x, int y) {
  tft_fill_rect(x, y + 35, 130, 18, GRAY);
  tft_fill_rect(x + 20, y + 53, 90, 16, GRAY);
  tft_fill_rect(x + 45, y + 69, 40, 40, GRAY);
  tft_fill_rect(x + 20, y + 109, 90, 14, GRAY);
}

void draw_forge_bg() {
  tft_fill(DARK);

  tft_fill_rect(0, 250, 240, 70, BROWN);

  tft_fill_rect(175, 185, 45, 50, ORANGE);
  tft_fill_rect(185, 165, 25, 70, RED);
  tft_fill_rect(190, 145, 15, 90, YELLOW);

  draw_anvil(55, 170);
}

// Game Drawing

void reset_game() {
  heatV = 40;
  progV = 0;
  timingV = 0;
  timingDir = 1;
  comboV = 0;
}

void draw_menu() {
  draw_forge_bg();

  draw_text(25, 25, "BLACKSMITH", YELLOW, 5);
  draw_sword(70, 80);

  tft_fill_rect(35, 245, 170, 35, GREEN);
  draw_text(70, 253, "A START", BLACK, 3);

  tft_fill_rect(35, 285, 170, 28, BLUE);
  draw_text(78, 292, "B INFO", WHITE, 2);
}

void draw_info() {
  tft_fill(BLACK);

  draw_text(28, 25, "HOW TO PLAY", CYAN, 3);
  draw_text(20, 80, "A HIT", YELLOW, 3);
  draw_text(20, 120, "B COOL", CYAN, 3);
  draw_text(20, 160, "HIT GREEN", GREEN, 3);
  draw_text(20, 200, "MAKE SWORD", WHITE, 2);

  draw_sword(130, 115);
}

void draw_game_frame() {
  draw_forge_bg();
  tft_fill_rect(0, 0, 240, 24, BLACK);
  draw_text(18, 5, "BLACKSMITH", YELLOW, 3);
}

void draw_bar(int x, int y, int value, uint16_t color) {
  if (value < 0) value = 0;
  if (value > 100) value = 100;

  tft_fill_rect(x, y, 150, 16, WHITE);
  tft_fill_rect(x + 1, y + 1, 148, 14, BLACK);

  int w = value * 148 / 100;
  if (w > 0) {
    tft_fill_rect(x + 1, y + 1, w, 14, color);
  }
}

void draw_game() {
  tft_fill_rect(0, 28, 240, 130, BLACK);

  uint16_t heatColor = ORANGE;
  if (heatV >= 40 && heatV <= 75) heatColor = GREEN;
  else if (heatV <= 90) heatColor = YELLOW;
  else heatColor = RED;

  draw_text(10, 35, "HEAT", ORANGE, 2);
  draw_bar(80, 35, heatV, heatColor);

  draw_text(10, 65, "PROG", GREEN, 2);
  draw_bar(80, 65, progV, GREEN);

  draw_text(10, 95, "C", WHITE, 2);

  tft_fill_rect(20, 120, 200, 18, WHITE);

  tft_fill_rect(20, 120, 36, 18, RED);
  tft_fill_rect(56, 120, 16, 18, YELLOW);
  tft_fill_rect(72, 120, 112, 18, GREEN);
  tft_fill_rect(184, 120, 16, 18, YELLOW);
  tft_fill_rect(200, 120, 20, 18, RED);

  int markerX = 20 + timingV * 13;
  if (markerX < 20) markerX = 20;
  if (markerX > 212) markerX = 212;

  tft_fill_rect(markerX, 114, 8, 30, WHITE);

  if (timingV >= 4 && timingV <= 12) {
    draw_text(65, 145, "GOOD HIT", GREEN, 2);
  } else {
    draw_text(85, 145, "WAIT", GRAY, 2);
  }
}

void draw_win() {
  tft_fill(GREEN);
  draw_text(45, 45, "FORGED", WHITE, 5);
  draw_sword(75, 120);
  draw_text(65, 285, "A MENU", WHITE, 3);
}

void draw_lose() {
  tft_fill(RED);
  draw_text(45, 45, "FAILED", WHITE, 5);
  draw_text(55, 120, "TOO HOT", YELLOW, 3);
  draw_anvil(55, 185);
  draw_text(28, 285, "A RETRY B MENU", WHITE, 2);
}

// Game Logic

void strike() {
  bool good = (timingV >= 4 && timingV <= 12);

  if (good) {
    comboV++;
    progV += 38 + comboV;

    tft_fill_rect(0, 28, 240, 130, WHITE);
    delay(4);
  } else {
    comboV = 0;
    progV += 22;
  }

  heatV += 10;

  if (progV >= 100) {
    progV = 100;
    state = WIN;
    draw_win();
    return;
  }

  if (heatV >= 115) {
    heatV = 115;
    state = LOSE;
    draw_lose();
    return;
  }
}

void cool() {
  heatV -= 24;
  if (heatV < 0) heatV = 0;
}

// Arduino Main

void setup() {
  pinMode(BTN_A, INPUT_PULLUP);
  pinMode(BTN_B, INPUT_PULLUP);

  tft_init();
  draw_menu();
}

void loop() {
  unsigned long now = millis();

  int aNow = digitalRead(BTN_A);
  int bNow = digitalRead(BTN_B);

  bool aPress = (lastA == HIGH && aNow == LOW);
  bool bPress = (lastB == HIGH && bNow == LOW);

  lastA = aNow;
  lastB = bNow;

  if (state == MENU) {
    if (aPress) {
      reset_game();
      state = GAME;
      draw_game_frame();
      draw_game();
    }

    if (bPress) {
      state = INFO;
      draw_info();
    }
  }

  else if (state == INFO) {
    if (aPress || bPress) {
      state = MENU;
      draw_menu();
    }
  }

  else if (state == GAME) {
    // fastest frame update
    if (now - lastFrame >= 1) {
      lastFrame = now;

      timingV += timingDir * 6;

      if (timingV >= 15) {
        timingV = 15;
        timingDir = -1;
      }

      if (timingV <= 0) {
        timingV = 0;
        timingDir = 1;
      }

      heatV -= 1;
      if (heatV < 0) heatV = 0;

      draw_game();
    }

    // faster button response
    if (aNow == LOW && now - lastHit >= 40) {
      lastHit = now;
      strike();
      if (state == GAME) draw_game();
    }

    if (bNow == LOW && now - lastCool >= 40) {
      lastCool = now;
      cool();
      if (state == GAME) draw_game();
    }
  }

  else if (state == WIN) {
    if (aPress) {
      state = MENU;
      draw_menu();
    }
  }

  else if (state == LOSE) {
    if (aPress) {
      reset_game();
      state = GAME;
      draw_game_frame();
      draw_game();
    }

    if (bPress) {
      state = MENU;
      draw_menu();
    }
  }
}
