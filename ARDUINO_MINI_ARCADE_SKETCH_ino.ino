#include <U8g2lib.h>
#include <Wire.h>

U8G2_SSD1306_128X64_NONAME_1_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);

// ---------------- Pins ----------------
const int JOY_X    = A0;
const int JOY_Y    = A1;
const int JOY_SW   = 2;
const int BTN_UP   = 3;
const int BTN_DOWN = 4;
const int BTN_SEL  = 5;
const int LED      = 6;
const int BUZ      = 8;

// Joystick settings
const bool INVERT_X = false;
const bool INVERT_Y = false;
const bool SWAP_XY  = true;

// ---------------- Menu ----------------
const char* games[] = {"Pong", "Dodge", "Breakout", "Space Shooter",
                       "Maze Runner", "Car Racing", "Tic-Tac-Toe", "Tetris"};
const int NGAMES  = 8;
const int VISIBLE = 4;
int sel = 0;
int topIdx = 0;
bool needRedraw = true;

// ---------------- Shared game data ----------------
const int MW = 21;
const int MH = 9;
byte maze[MH][MW];

uint16_t tboard[16];   // Tetris board, one bit per cell

// Tetris pieces: I, J, L, O, S, T, Z with 4 rotations each (4x4 bitmaps)
const uint16_t PIECES[7][4] PROGMEM = {
  {0x0F00, 0x2222, 0x00F0, 0x4444},
  {0x44C0, 0x8E00, 0x6440, 0x0E20},
  {0x4460, 0x0E80, 0xC440, 0x2E00},
  {0xCC00, 0xCC00, 0xCC00, 0xCC00},
  {0x06C0, 0x8C40, 0x6C00, 0x4620},
  {0x0E40, 0x4C40, 0x4E00, 0x4640},
  {0x0C60, 0x4C80, 0xC600, 0x2640}
};

// ---------------- Helpers ----------------
bool btnPressed(int pin) {
  if (digitalRead(pin) == LOW) {
    delay(30);
    if (digitalRead(pin) == LOW) {
      while (digitalRead(pin) == LOW) {}
      delay(30);
      return true;
    }
  }
  return false;
}

int readDir(int pin, bool inv) {
  int v = analogRead(pin);
  int d = 0;
  if (v < 300) d = -1;
  else if (v > 700) d = 1;
  return inv ? -d : d;
}

int axisX() { return SWAP_XY ? readDir(JOY_Y, INVERT_X) : readDir(JOY_X, INVERT_X); }
int axisY() { return SWAP_XY ? readDir(JOY_X, INVERT_Y) : readDir(JOY_Y, INVERT_Y); }

bool exitPressed() {
  if (digitalRead(JOY_SW) == LOW) {
    while (digitalRead(JOY_SW) == LOW) {}
    delay(50);
    return true;
  }
  return false;
}

void drawResult(const char* l1, const char* l2) {
  u8g2.firstPage();
  do {
    u8g2.setFont(u8g2_font_7x13B_tr);
    u8g2.drawStr(25, 26, l1);
    u8g2.setFont(u8g2_font_6x10_tr);
    u8g2.drawStr(30, 46, l2);
  } while (u8g2.nextPage());
}

void showResult(const char* l1, const char* l2) {
  digitalWrite(LED, HIGH);
  tone(BUZ, 300, 150);
  drawResult(l1, l2);
  delay(2000);
  digitalWrite(LED, LOW);
}

void showWin(const char* l1, const char* l2) {
  digitalWrite(LED, HIGH);
  tone(BUZ, 1500, 120);
  delay(130);
  tone(BUZ, 2000, 200);
  drawResult(l1, l2);
  delay(2000);
  digitalWrite(LED, LOW);
}

// ---------------- Start-up screen ----------------
void showSplash() {
  u8g2.firstPage();
  do {
    u8g2.drawFrame(0, 0, 128, 64);
    u8g2.setFont(u8g2_font_7x13B_tr);
    u8g2.drawStr(36, 28, "BUILT BY");
    u8g2.drawStr(43, 46, "JOSEPH");
  } while (u8g2.nextPage());

  tone(BUZ, 1000, 80);
  delay(120);
  tone(BUZ, 1500, 120);
  delay(4780);          // total about 5 seconds on screen
}

// ---------------- Setup ----------------
void setup() {
  pinMode(JOY_SW, INPUT_PULLUP);
  pinMode(BTN_UP, INPUT_PULLUP);
  pinMode(BTN_DOWN, INPUT_PULLUP);
  pinMode(BTN_SEL, INPUT_PULLUP);
  pinMode(LED, OUTPUT);
  pinMode(BUZ, OUTPUT);
  u8g2.begin();
  showSplash();
  randomSeed(analogRead(A3));
}

// ---------------- Menu ----------------
void drawMenu() {
  if (sel < topIdx) topIdx = sel;
  if (sel >= topIdx + VISIBLE) topIdx = sel - VISIBLE + 1;

  u8g2.firstPage();
  do {
    u8g2.setFont(u8g2_font_6x10_tr);
    u8g2.drawStr(31, 9, "SELECT GAME");
    if (topIdx > 0) u8g2.drawStr(121, 9, "^");
    if (topIdx + VISIBLE < NGAMES) u8g2.drawStr(121, 62, "v");
    for (int i = 0; i < VISIBLE; i++) {
      int g = topIdx + i;
      if (g >= NGAMES) break;
      int y = 23 + i * 13;
      if (g == sel) {
        u8g2.drawBox(8, y - 9, 112, 11);
        u8g2.setDrawColor(0);
        u8g2.drawStr(20, y, games[g]);
        u8g2.setDrawColor(1);
      } else {
        u8g2.drawStr(20, y, games[g]);
      }
    }
  } while (u8g2.nextPage());
}

void loop() {
  if (needRedraw) {
    drawMenu();
    needRedraw = false;
  }

  if (btnPressed(BTN_UP)) {
    sel = (sel + NGAMES - 1) % NGAMES;
    tone(BUZ, 800, 40);
    needRedraw = true;
  }
  if (btnPressed(BTN_DOWN)) {
    sel = (sel + 1) % NGAMES;
    tone(BUZ, 800, 40);
    needRedraw = true;
  }
  if (btnPressed(BTN_SEL)) {
    tone(BUZ, 1200, 80);
    delay(150);
    switch (sel) {
      case 0: playPong();     break;
      case 1: playDodge();    break;
      case 2: playBreakout(); break;
      case 3: playShooter();  break;
      case 4: playMaze();     break;
      case 5: playRace();     break;
      case 6: playTTT();      break;
      case 7: playTetris();   break;
    }
    needRedraw = true;
  }
}

// ================= PONG =================
void playPong() {
  const int PH = 14;
  int py = 25, cy = 25;
  int bx = 64, by = 32, vx = 2, vy = 1;
  int ps = 0, cs = 0;
  unsigned long last = 0;
  char buf[16];

  while (true) {
    if (exitPressed()) return;

    if (millis() - last >= 25) {
      last = millis();

      py += axisY() * 3;
      if (py < 0) py = 0;
      if (py > 64 - PH) py = 64 - PH;

      if (by > cy + PH / 2 + 2) cy += 1;
      else if (by < cy + PH / 2 - 2) cy -= 1;
      if (cy < 0) cy = 0;
      if (cy > 64 - PH) cy = 64 - PH;

      bx += vx;
      by += vy;
      if (by <= 0)  { by = 0;  vy = -vy; }
      if (by >= 61) { by = 61; vy = -vy; }

      if (vx < 0 && bx <= 5 && bx >= 0 && by + 3 >= py && by <= py + PH) {
        vx = -vx;
        bx = 6;
        vy = (by + 1 - (py + PH / 2)) / 3;
        tone(BUZ, 900, 30);
      }
      if (vx > 0 && bx + 3 >= 123 && bx <= 126 && by + 3 >= cy && by <= cy + PH) {
        vx = -vx;
        bx = 119;
        vy = (by + 1 - (cy + PH / 2)) / 3;
        tone(BUZ, 700, 30);
      }

      bool scored = false;
      if (bx < -3)  { cs++; scored = true; vx = 2; }
      if (bx > 130) { ps++; scored = true; vx = -2; }
      if (scored) {
        digitalWrite(LED, HIGH);
        tone(BUZ, 400, 150);
        delay(500);
        digitalWrite(LED, LOW);
        bx = 64;
        by = random(10, 50);
        vy = random(-1, 2);
        if (ps >= 5 || cs >= 5) {
          sprintf(buf, "%d - %d", ps, cs);
          if (ps >= 5) showWin("YOU WIN", buf);
          else         showResult("YOU LOSE", buf);
          return;
        }
      }

      sprintf(buf, "%d   %d", ps, cs);
      u8g2.firstPage();
      do {
        u8g2.setFont(u8g2_font_6x10_tr);
        u8g2.drawStr(54, 9, buf);
        for (int y = 12; y < 64; y += 6) u8g2.drawBox(63, y, 1, 3);
        u8g2.drawBox(2, py, 3, PH);
        u8g2.drawBox(123, cy, 3, PH);
        u8g2.drawBox(bx, by, 3, 3);
      } while (u8g2.nextPage());
    }
  }
}

// ================= DODGE =================
void playDodge() {
  const int N = 6;
  int bx[N], by[N];
  bool on[N];
  for (int i = 0; i < N; i++) on[i] = false;

  int px = 59;
  int score = 0;
  int speed = 2;
  int spawnMs = 700;
  unsigned long last = 0, lastSpawn = 0;
  char buf[16];

  while (true) {
    if (exitPressed()) return;

    if (millis() - last >= 30) {
      last = millis();

      px += axisX() * 4;
      if (px < 0) px = 0;
      if (px > 118) px = 118;

      if (millis() - lastSpawn >= (unsigned long)spawnMs) {
        lastSpawn = millis();
        for (int i = 0; i < N; i++) {
          if (!on[i]) {
            on[i] = true;
            bx[i] = random(0, 122);
            by[i] = -6;
            break;
          }
        }
      }

      bool dead = false;
      for (int i = 0; i < N; i++) {
        if (!on[i]) continue;
        by[i] += speed;
        if (by[i] >= 64) {
          on[i] = false;
          score++;
          if (score % 8 == 0) {
            if (speed < 4) speed++;
            if (spawnMs > 300) spawnMs -= 60;
          }
          continue;
        }
        if (by[i] + 6 > 58 && by[i] < 62 && bx[i] + 6 > px && bx[i] < px + 10) {
          dead = true;
        }
      }

      if (dead) {
        sprintf(buf, "Score: %d", score);
        showResult("GAME OVER", buf);
        return;
      }

      sprintf(buf, "%d", score);
      u8g2.firstPage();
      do {
        u8g2.setFont(u8g2_font_5x7_tr);
        u8g2.drawStr(0, 7, buf);
        for (int i = 0; i < N; i++) {
          if (on[i] && by[i] >= 0) u8g2.drawBox(bx[i], by[i], 6, 6);
        }
        u8g2.drawBox(px, 58, 10, 4);
      } while (u8g2.nextPage());
    }
  }
}

// ================= BREAKOUT =================
void playBreakout() {
  const int PW = 20;
  byte bricks[3] = {255, 255, 255};
  int left = 24;
  int px = 54;
  int bx = 62, by = 57, vx = 2, vy = -2;
  int score = 0, lives = 3;
  bool serve = true;
  unsigned long last = 0;
  char buf[16];

  while (true) {
    if (exitPressed()) return;

    if (millis() - last >= 25) {
      last = millis();

      px += axisX() * 4;
      if (px < 0) px = 0;
      if (px > 128 - PW) px = 128 - PW;

      if (serve) {
        bx = px + PW / 2 - 1;
        by = 57;
        if (digitalRead(BTN_SEL) == LOW) {
          serve = false;
          vx = random(2) ? 2 : -2;
          vy = -2;
        }
      } else {
        bx += vx;
        by += vy;
        if (bx <= 0)   { bx = 0;   vx = -vx; }
        if (bx >= 125) { bx = 125; vx = -vx; }
        if (by <= 8)   { by = 8;   vy = -vy; }

        int cx = bx + 1;
        int cy = by + 1;
        if (cy >= 10 && cy < 31) {
          int r = (cy - 10) / 7;
          int c = cx / 16;
          if ((cy - 10) % 7 < 5 && (cx % 16) < 14 && (bricks[r] & (1 << c))) {
            bricks[r] &= ~(1 << c);
            vy = -vy;
            score++;
            left--;
            tone(BUZ, 1200, 25);
          }
        }

        if (vy > 0 && by + 3 >= 61 && by < 62 && bx + 3 >= px && bx <= px + PW) {
          by = 58;
          vy = -2;
          int off = (bx + 1) - (px + PW / 2);
          vx = off / 3;
          if (vx > 3) vx = 3;
          if (vx < -3) vx = -3;
          if (vx == 0) vx = random(2) ? 1 : -1;
          tone(BUZ, 800, 25);
        }

        if (by > 63) {
          lives--;
          digitalWrite(LED, HIGH);
          tone(BUZ, 300, 150);
          delay(400);
          digitalWrite(LED, LOW);
          if (lives <= 0) {
            sprintf(buf, "Score: %d", score);
            showResult("GAME OVER", buf);
            return;
          }
          serve = true;
        }

        if (left <= 0) {
          sprintf(buf, "Score: %d", score);
          showWin("YOU WIN", buf);
          return;
        }
      }

      sprintf(buf, "S:%d L:%d", score, lives);
      u8g2.firstPage();
      do {
        u8g2.setFont(u8g2_font_5x7_tr);
        u8g2.drawStr(0, 7, buf);
        if (serve) u8g2.drawStr(34, 48, "Press SELECT");
        for (int r = 0; r < 3; r++) {
          for (int c = 0; c < 8; c++) {
            if (bricks[r] & (1 << c)) u8g2.drawBox(c * 16, 10 + r * 7, 14, 5);
          }
        }
        u8g2.drawBox(px, 61, PW, 3);
        u8g2.drawBox(bx, by, 3, 3);
      } while (u8g2.nextPage());
    }
  }
}

// ================= SPACE SHOOTER =================
void playShooter() {
  const int NB = 4;
  const int NE = 5;
  int bx[NB], by[NB];
  bool bon[NB];
  int ex[NE], ey[NE];
  bool eon[NE];
  for (int i = 0; i < NB; i++) bon[i] = false;
  for (int i = 0; i < NE; i++) eon[i] = false;

  int sx = 60;
  int score = 0, lives = 3;
  int spawnMs = 900;
  unsigned int tick = 0;
  unsigned long last = 0, lastShot = 0, lastSpawn = 0;
  char buf[16];

  while (true) {
    if (exitPressed()) return;

    unsigned long now = millis();
    if (now - last >= 30) {
      last = now;
      tick++;

      sx += axisX() * 4;
      if (sx < 0) sx = 0;
      if (sx > 119) sx = 119;

      if (digitalRead(BTN_SEL) == LOW && now - lastShot > 220) {
        for (int i = 0; i < NB; i++) {
          if (!bon[i]) {
            bon[i] = true;
            bx[i] = sx + 4;
            by[i] = 54;
            lastShot = now;
            tone(BUZ, 1500, 15);
            break;
          }
        }
      }

      if (now - lastSpawn >= (unsigned long)spawnMs) {
        lastSpawn = now;
        for (int i = 0; i < NE; i++) {
          if (!eon[i]) {
            eon[i] = true;
            ex[i] = random(0, 121);
            ey[i] = -5;
            break;
          }
        }
      }

      for (int i = 0; i < NB; i++) {
        if (bon[i]) {
          by[i] -= 4;
          if (by[i] < -3) bon[i] = false;
        }
      }

      int every = (score >= 10) ? 1 : 2;
      int step  = (score >= 25) ? 2 : 1;
      bool dead = false;

      for (int i = 0; i < NE; i++) {
        if (!eon[i]) continue;
        if (tick % every == 0) ey[i] += step;

        for (int j = 0; j < NB; j++) {
          if (bon[j] && bx[j] >= ex[i] && bx[j] < ex[i] + 7 &&
              by[j] < ey[i] + 5 && by[j] + 3 > ey[i]) {
            bon[j] = false;
            eon[i] = false;
            score++;
            tone(BUZ, 600, 40);
            spawnMs = max(350, 900 - score * 20);
            break;
          }
        }
        if (!eon[i]) continue;

        if (ey[i] + 5 > 56 && ex[i] < sx + 9 && ex[i] + 7 > sx) {
          eon[i] = false;
          lives--;
          tone(BUZ, 250, 120);
          digitalWrite(LED, HIGH);
          if (lives <= 0) dead = true;
          continue;
        }

        if (ey[i] >= 64) {
          eon[i] = false;
          lives--;
          tone(BUZ, 250, 120);
          digitalWrite(LED, HIGH);
          if (lives <= 0) dead = true;
        }
      }

      if (dead) {
        sprintf(buf, "Score: %d", score);
        showResult("GAME OVER", buf);
        return;
      }
      if (now - lastShot > 100) digitalWrite(LED, LOW);

      sprintf(buf, "S:%d L:%d", score, lives);
      u8g2.firstPage();
      do {
        u8g2.setFont(u8g2_font_5x7_tr);
        u8g2.drawStr(0, 7, buf);
        for (int i = 0; i < NB; i++) {
          if (bon[i] && by[i] >= 0) u8g2.drawVLine(bx[i], by[i], 3);
        }
        for (int i = 0; i < NE; i++) {
          if (eon[i] && ey[i] >= 0) u8g2.drawBox(ex[i], ey[i], 7, 5);
        }
        u8g2.drawTriangle(sx + 4, 56, sx, 62, sx + 8, 62);
      } while (u8g2.nextPage());
    }
  }
}

// ================= MAZE RUNNER =================
void genMaze() {
  for (int y = 0; y < MH; y++) {
    for (int x = 0; x < MW; x++) maze[y][x] = 1;
  }
  byte stx[44], sty[44];
  int sp = 0;
  int cx = 1, cy = 1;
  maze[1][1] = 0;
  stx[sp] = cx;
  sty[sp] = cy;
  sp++;

  while (sp > 0) {
    cx = stx[sp - 1];
    cy = sty[sp - 1];
    int dirs[4];
    int n = 0;
    if (cy >= 3      && maze[cy - 2][cx] == 1) dirs[n++] = 0;
    if (cy <= MH - 4 && maze[cy + 2][cx] == 1) dirs[n++] = 1;
    if (cx >= 3      && maze[cy][cx - 2] == 1) dirs[n++] = 2;
    if (cx <= MW - 4 && maze[cy][cx + 2] == 1) dirs[n++] = 3;
    if (n == 0) { sp--; continue; }

    int d = dirs[random(n)];
    int dx = 0, dy = 0;
    if (d == 0) dy = -2;
    else if (d == 1) dy = 2;
    else if (d == 2) dx = -2;
    else dx = 2;

    maze[cy + dy / 2][cx + dx / 2] = 0;
    maze[cy + dy][cx + dx] = 0;
    stx[sp] = cx + dx;
    sty[sp] = cy + dy;
    sp++;
  }
}

void playMaze() {
  genMaze();
  int px = 1, py = 1;
  bool dirty = true;
  unsigned long start = millis(), last = 0;
  unsigned long lastSec = 999;
  char buf[16];

  while (true) {
    if (exitPressed()) return;

    unsigned long now = millis();
    if (now - last >= 110) {
      last = now;

      int dx = axisX();
      int dy = axisY();
      if (dx != 0) dy = 0;

      if (dx != 0 || dy != 0) {
        int nx = px + dx;
        int ny = py + dy;
        if (nx >= 0 && nx < MW && ny >= 0 && ny < MH && maze[ny][nx] == 0) {
          px = nx;
          py = ny;
          dirty = true;
        }
      }

      unsigned long sec = (now - start) / 1000;
      if (sec != lastSec) {
        lastSec = sec;
        dirty = true;
      }

      if (px == MW - 2 && py == MH - 2) {
        sprintf(buf, "Time: %lus", sec);
        showWin("YOU WIN", buf);
        return;
      }

      if (dirty) {
        dirty = false;
        sprintf(buf, "%lus", sec);
        u8g2.firstPage();
        do {
          u8g2.setFont(u8g2_font_5x7_tr);
          u8g2.drawStr(0, 7, buf);
          for (int y = 0; y < MH; y++) {
            for (int x = 0; x < MW; x++) {
              if (maze[y][x]) u8g2.drawBox(1 + x * 6, 9 + y * 6, 6, 6);
            }
          }
          u8g2.drawFrame(1 + (MW - 2) * 6 + 1, 9 + (MH - 2) * 6 + 1, 4, 4);
          u8g2.drawBox(1 + px * 6 + 1, 9 + py * 6 + 1, 4, 4);
        } while (u8g2.nextPage());
      }
    }
  }
}

// ================= CAR RACING =================
void playRace() {
  const int ROAD_L = 24;
  const int ROAD_R = 104;
  const int N = 4;
  int ox[N], oy[N];
  bool on[N];
  for (int i = 0; i < N; i++) on[i] = false;

  int px = 60;
  int score = 0;
  int speed = 2;
  int spawnMs = 1000;
  int stripe = 0;
  unsigned long last = 0, lastSpawn = 0;
  char buf[16];

  while (true) {
    if (exitPressed()) return;

    unsigned long now = millis();
    if (now - last >= 30) {
      last = now;

      px += axisX() * 4;
      if (px < ROAD_L + 2) px = ROAD_L + 2;
      if (px > ROAD_R - 10) px = ROAD_R - 10;

      speed = 2 + score / 12;
      if (speed > 4) speed = 4;
      stripe = (stripe + speed) % 16;

      if (now - lastSpawn >= (unsigned long)spawnMs) {
        bool clear = true;
        for (int i = 0; i < N; i++) {
          if (on[i] && oy[i] < 16) clear = false;
        }
        if (clear) {
          lastSpawn = now;
          for (int i = 0; i < N; i++) {
            if (!on[i]) {
              on[i] = true;
              ox[i] = random(ROAD_L + 2, ROAD_R - 9);
              oy[i] = 0;
              break;
            }
          }
        }
      }

      bool dead = false;
      for (int i = 0; i < N; i++) {
        if (!on[i]) continue;
        oy[i] += speed + 1;
        if (oy[i] >= 64) {
          on[i] = false;
          score++;
          tone(BUZ, 1300, 20);
          spawnMs = max(550, 1000 - score * 15);
          continue;
        }
        if (px < ox[i] + 8 && px + 8 > ox[i] && 52 < oy[i] + 10 && 62 > oy[i]) {
          dead = true;
        }
      }

      if (dead) {
        sprintf(buf, "Score: %d", score);
        showResult("CRASH!", buf);
        return;
      }

      sprintf(buf, "%d", score);
      u8g2.firstPage();
      do {
        u8g2.setFont(u8g2_font_5x7_tr);
        u8g2.drawStr(0, 7, buf);
        u8g2.drawVLine(ROAD_L, 0, 64);
        u8g2.drawVLine(ROAD_R, 0, 64);
        for (int k = -1; k < 4; k++) {
          int y = stripe + k * 16;
          if (y < 0) {
            if (y + 8 > 0) u8g2.drawBox(63, 0, 2, y + 8);
          } else {
            u8g2.drawBox(63, y, 2, 8);
          }
        }
        for (int i = 0; i < N; i++) {
          if (on[i]) {
            u8g2.drawFrame(ox[i], oy[i], 8, 10);
            u8g2.drawBox(ox[i] + 2, oy[i] + 3, 4, 4);
          }
        }
        u8g2.drawBox(px, 52, 8, 10);
        u8g2.setDrawColor(0);
        u8g2.drawBox(px + 2, 54, 4, 3);
        u8g2.setDrawColor(1);
      } while (u8g2.nextPage());
    }
  }
}

// ================= TIC-TAC-TOE =================
const byte TLINES[8][3] = {
  {0, 1, 2}, {3, 4, 5}, {6, 7, 8},
  {0, 3, 6}, {1, 4, 7}, {2, 5, 8},
  {0, 4, 8}, {2, 4, 6}
};

// 0 = no result yet, 1 = you win, 2 = computer wins, 3 = draw
int tttWinner(byte *b) {
  for (int i = 0; i < 8; i++) {
    byte x = TLINES[i][0], y = TLINES[i][1], z = TLINES[i][2];
    if (b[x] && b[x] == b[y] && b[x] == b[z]) return b[x];
  }
  for (int i = 0; i < 9; i++) {
    if (!b[i]) return 0;
  }
  return 3;
}

// Empty square that would complete a line for "who", or -1
int tttFind(byte *b, byte who) {
  for (int i = 0; i < 8; i++) {
    int cnt = 0, empty = -1;
    for (int k = 0; k < 3; k++) {
      byte v = b[TLINES[i][k]];
      if (v == who) cnt++;
      else if (v == 0) empty = TLINES[i][k];
    }
    if (cnt == 2 && empty >= 0) return empty;
  }
  return -1;
}

int tttRandomEmpty(byte *b) {
  int n = 0;
  for (int i = 0; i < 9; i++) if (!b[i]) n++;
  if (n == 0) return -1;
  int k = random(n);
  for (int i = 0; i < 9; i++) {
    if (!b[i]) {
      if (k == 0) return i;
      k--;
    }
  }
  return -1;
}

int tttCpu(byte *b) {
  if (random(100) < 15) return tttRandomEmpty(b);   // sometimes a random move, so it can be beaten
  int m = tttFind(b, 2);                            // win
  if (m >= 0) return m;
  m = tttFind(b, 1);                                // block
  if (m >= 0) return m;
  if (!b[4]) return 4;                              // centre
  const byte corners[4] = {0, 2, 6, 8};
  int start = random(4);
  for (int i = 0; i < 4; i++) {
    byte c = corners[(start + i) & 3];
    if (!b[c]) return c;
  }
  return tttRandomEmpty(b);
}

void drawTTT(byte *b, int cx, int cy, int ps, int cs) {
  const int GX = 34, GY = 2;
  char b1[6], b2[6];
  sprintf(b1, "%d", ps);
  sprintf(b2, "%d", cs);
  u8g2.firstPage();
  do {
    u8g2.setFont(u8g2_font_5x7_tr);
    u8g2.drawStr(0, 10, "YOU");
    u8g2.drawStr(0, 20, b1);
    u8g2.drawStr(98, 10, "CPU");
    u8g2.drawStr(98, 20, b2);

    u8g2.drawVLine(GX + 20, GY, 60);
    u8g2.drawVLine(GX + 40, GY, 60);
    u8g2.drawHLine(GX, GY + 20, 60);
    u8g2.drawHLine(GX, GY + 40, 60);

    for (int i = 0; i < 9; i++) {
      int x = GX + (i % 3) * 20;
      int y = GY + (i / 3) * 20;
      if (b[i] == 1) {
        u8g2.drawLine(x + 4, y + 4, x + 15, y + 15);
        u8g2.drawLine(x + 15, y + 4, x + 4, y + 15);
      } else if (b[i] == 2) {
        u8g2.drawCircle(x + 10, y + 10, 6);
      }
    }
    u8g2.drawFrame(GX + cx * 20 + 1, GY + cy * 20 + 1, 18, 18);
  } while (u8g2.nextPage());
}

// Joystick moves the cursor, SELECT places your X.
void playTTT() {
  byte b[9];
  for (int i = 0; i < 9; i++) b[i] = 0;
  int cx = 1, cy = 1;
  int ps = 0, cs = 0;
  unsigned long lastMove = 0;
  bool dirty = true;
  char buf[16];

  while (true) {
    if (exitPressed()) return;
    unsigned long now = millis();

    int dx = axisX();
    int dy = axisY();
    if ((dx != 0 || dy != 0) && now - lastMove >= 170) {
      lastMove = now;
      if (dx != 0) cx = constrain(cx + dx, 0, 2);
      else         cy = constrain(cy + dy, 0, 2);
      tone(BUZ, 600, 15);
      dirty = true;
    }

    if (btnPressed(BTN_SEL)) {
      int idx = cy * 3 + cx;
      if (b[idx] == 0) {
        b[idx] = 1;
        tone(BUZ, 1000, 30);
        int w = tttWinner(b);
        if (w == 0) {
          drawTTT(b, cx, cy, ps, cs);
          delay(450);
          int m = tttCpu(b);
          if (m >= 0) {
            b[m] = 2;
            tone(BUZ, 700, 30);
          }
          w = tttWinner(b);
        }
        drawTTT(b, cx, cy, ps, cs);
        dirty = false;

        if (w != 0) {
          delay(600);
          if (w == 1)      ps++;
          else if (w == 2) cs++;
          sprintf(buf, "You %d  CPU %d", ps, cs);
          if (w == 1)      showWin("YOU WIN", buf);
          else if (w == 2) showResult("YOU LOSE", buf);
          else             showResult("DRAW", buf);
          for (int i = 0; i < 9; i++) b[i] = 0;
          cx = 1; cy = 1;
          dirty = true;
        }
      }
    }

    if (dirty) {
      drawTTT(b, cx, cy, ps, cs);
      dirty = false;
    }
  }
}

// ================= TETRIS =================
uint16_t pieceShape(int p, int rot) {
  return pgm_read_word(&PIECES[p][rot]);
}

bool tFits(int p, int rot, int x, int y) {
  uint16_t s = pieceShape(p, rot);
  for (int r = 0; r < 4; r++) {
    for (int c = 0; c < 4; c++) {
      if (s & (0x8000u >> (r * 4 + c))) {
        int bx = x + c;
        int by = y + r;
        if (bx < 0 || bx >= 10 || by >= 16) return false;
        if (by >= 0 && (tboard[by] & (1 << bx))) return false;
      }
    }
  }
  return true;
}

void tLock(int p, int rot, int x, int y) {
  uint16_t s = pieceShape(p, rot);
  for (int r = 0; r < 4; r++) {
    for (int c = 0; c < 4; c++) {
      if (s & (0x8000u >> (r * 4 + c))) {
        int bx = x + c;
        int by = y + r;
        if (by >= 0 && by < 16 && bx >= 0 && bx < 10) tboard[by] |= (1 << bx);
      }
    }
  }
}

int tClear() {
  int n = 0;
  for (int r = 15; r >= 0; r--) {
    if (tboard[r] == 0x03FF) {
      for (int k = r; k > 0; k--) tboard[k] = tboard[k - 1];
      tboard[0] = 0;
      n++;
      r++;              // check the same row again
    }
  }
  return n;
}

void drawTetris(int p, int rot, int px, int py, int nxt, unsigned int score) {
  char buf[8];
  sprintf(buf, "%u", score);
  uint16_t cur = pieceShape(p, rot);
  uint16_t nx  = pieceShape(nxt, 0);

  u8g2.firstPage();
  do {
    u8g2.setFont(u8g2_font_5x7_tr);
    u8g2.drawStr(0, 8, "SCORE");
    u8g2.drawStr(0, 18, buf);
    u8g2.drawStr(90, 8, "NEXT");

    u8g2.drawVLine(43, 0, 64);
    u8g2.drawVLine(84, 0, 64);

    for (int r = 0; r < 16; r++) {
      for (int c = 0; c < 10; c++) {
        if (tboard[r] & (1 << c)) u8g2.drawBox(44 + c * 4, r * 4, 3, 3);
      }
    }
    for (int r = 0; r < 4; r++) {
      for (int c = 0; c < 4; c++) {
        uint16_t bit = 0x8000u >> (r * 4 + c);
        if (cur & bit) {
          int by = py + r;
          if (by >= 0) u8g2.drawBox(44 + (px + c) * 4, by * 4, 3, 3);
        }
        if (nx & bit) u8g2.drawBox(92 + c * 4, 18 + r * 4, 3, 3);
      }
    }
  } while (u8g2.nextPage());
}

// Joystick left/right moves, joystick down drops faster, SELECT rotates.
void playTetris() {
  for (int i = 0; i < 16; i++) tboard[i] = 0;

  int p = random(7);
  int nxt = random(7);
  int rot = 0, px = 3, py = 0;
  unsigned int score = 0;
  int lines = 0;
  bool dirty = true;
  bool prevSel = false;
  unsigned long lastDrop = millis(), lastMove = 0, lastSoft = 0, softBlock = 0;
  char buf[16];
  const int pts[5] = {0, 10, 30, 60, 100};

  while (true) {
    if (exitPressed()) return;
    unsigned long now = millis();

    // rotate
    bool selNow = (digitalRead(BTN_SEL) == LOW);
    if (selNow && !prevSel) {
      int nr = (rot + 1) & 3;
      if (tFits(p, nr, px, py))          { rot = nr; dirty = true; tone(BUZ, 900, 15); }
      else if (tFits(p, nr, px - 1, py)) { rot = nr; px--; dirty = true; }
      else if (tFits(p, nr, px + 1, py)) { rot = nr; px++; dirty = true; }
    }
    prevSel = selNow;

    // move left or right
    int dx = axisX();
    if (dx != 0 && now - lastMove >= 120) {
      lastMove = now;
      if (tFits(p, rot, px + dx, py)) { px += dx; dirty = true; }
    }

    // gravity and soft drop
    int dropMs = 600 - (lines / 5) * 50;
    if (dropMs < 120) dropMs = 120;
    bool soft = (axisY() > 0) && (now >= softBlock);
    bool doDrop = false;
    if (soft && now - lastSoft >= 50) { lastSoft = now; doDrop = true; }
    else if (now - lastDrop >= (unsigned long)dropMs) doDrop = true;

    if (doDrop) {
      lastDrop = now;
      if (tFits(p, rot, px, py + 1)) {
        py++;
        dirty = true;
      } else {
        tLock(p, rot, px, py);
        int n = tClear();
        if (n > 0) {
          score += pts[n];
          lines += n;
          tone(BUZ, 1500, 80);
        } else {
          tone(BUZ, 300, 20);
        }
        p = nxt;
        nxt = random(7);
        rot = 0; px = 3; py = 0;
        softBlock = now + 250;
        dirty = true;
        if (!tFits(p, rot, px, py)) {
          sprintf(buf, "Score: %u", score);
          showResult("GAME OVER", buf);
          return;
        }
      }
    }

    if (dirty) {
      drawTetris(p, rot, px, py, nxt, score);
      dirty = false;
    }
  }
}