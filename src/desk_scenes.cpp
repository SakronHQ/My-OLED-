#include "desk_scenes.h"
#include <cstdio>
#include <initializer_list>
#include <math.h>

namespace desk {

// U8g2 line endpoints are unsigned. Clip scrolling scenery before passing it in.
static void landscapeLine(U8G2& d, int x1, int y1, int x2, int y2) {
  if (x2 < 0 || x1 > 127) return;
  int left = x1 < 0 ? 0 : x1, right = x2 > 127 ? 127 : x2;
  int rise = y2 - y1, run = x2 - x1;
  d.drawLine(left, y1 + (left - x1) * rise / run, right, y1 + (right - x1) * rise / run);
}

void train(U8G2& d, uint32_t now) {
  d.drawDisc(106, 10, 6);
  d.setDrawColor(0);
  d.drawDisc(109, 8, 5);
  d.setDrawColor(1);
  for (int i = 0; i < 8; ++i) d.drawPixel(3 + i * 16, 3 + (i * 11) % 13);
  for (int x = -int((now / 110) % 58); x < 128; x += 58) {
    landscapeLine(d, x, 36, x + 20, 19);
    landscapeLine(d, x + 20, 19, x + 40, 34);
    landscapeLine(d, x + 40, 34, x + 48, 28);
    landscapeLine(d, x + 48, 28, x + 58, 36);
  }
  int bob = (now / 200) % 2;
  // Carriage, engine cab and boiler move together above the rails.
  d.setDrawColor(0); d.drawBox(12, 35 + bob, 33, 16); d.setDrawColor(1);
  d.drawFrame(12, 35 + bob, 33, 16);
  for (int x = 15; x < 43; x += 8) d.drawBox(x, 38 + bob, 5, 5);
  d.drawHLine(45, 49, 8);
  d.drawFrame(53, 32 + bob, 15, 19);
  d.drawBox(51, 30 + bob, 18, 3);
  d.drawBox(68, 39 + bob, 26, 12);
  d.drawBox(85, 32 + bob, 5, 8); d.drawHLine(83, 32 + bob, 9);
  d.drawTriangle(94, 45, 102, 51, 94, 51);
  for (int x : {19, 38, 60, 74, 88}) {
    d.drawCircle(x, 53, 3);
    int spoke = int((now / 95) % 4);
    d.drawPixel(x + (spoke == 0) - (spoke == 2), 53 + (spoke == 1) - (spoke == 3));
  }
  for (int i = 0; i < 3; i++) {
    int age = (now / 45 + i * 11) % 33;
    if (age < 29) d.drawCircle(87 - age, 28 - age / 2, 1 + age / 9);
  }
  d.drawHLine(0, 57, 128);
  for (int x = 9 - int((now / 24) % 10); x < 131; x += 10) landscapeLine(d, x - 3, 62, x, 59);
  int pole = 145 - int((now / 20) % 166);
  d.drawVLine(pole, 16, 47); d.drawHLine(pole - 5, 18, 11);
}

void riverBoat(U8G2& d, uint32_t now) {
  d.drawDisc(104, 11, 7);
  d.setDrawColor(0); d.drawDisc(108, 8, 6); d.setDrawColor(1);
  for (int i = 0; i < 4; ++i) {
    int x = (i * 39 - int(now / 32 % 39) + 156) % 156 - 14;
    int height = 15 + (i * 7) % 12;
    d.drawLine(x, 40, x + 12, 40 - height);
    d.drawLine(x + 12, 40 - height, x + 27, 40);
    d.drawLine(x + 27, 40, x + 39, 40 - height / 2);
  }
  int bob = roundf(2 * sinf(now * 0.003f));
  int wake = (now / 80) % 12;
  landscapeLine(d, 0, 49 + bob, 35, 47 + bob);
  landscapeLine(d, 35, 47 + bob, 94, 49 + bob);
  d.drawTriangle(35, 43 + bob, 99, 43 + bob, 90, 53 + bob);
  d.drawHLine(42, 44 + bob, 52);
  d.drawBox(57, 36 + bob, 24, 8);
  d.drawBox(61, 32 + bob, 12, 4);
  d.drawVLine(67, 26 + bob, 6);
  d.drawLine(68, 27 + bob, 77, 34 + bob);
  for (int i = 0; i < 4; ++i) {
    int x = (wake + i * 31) % 125;
    d.drawHLine(x, 56 + (i % 2) * 4, 12 + i % 3 * 5);
  }
  d.drawHLine(0, 63, 128);
}

void cableCar(U8G2& d, uint32_t now) {
  for (int i = 0; i < 3; ++i) d.drawDisc(14 + i * 48, 10 + (i % 2) * 5, 4);
  landscapeLine(d, 0, 19, 128, 10);
  int x = 5 + int((now / 34) % 116);
  int y = 18 - x * 9 / 128;
  d.drawLine(x, y, x, y + 10);
  d.drawHLine(x - 10, y + 10, 21);
  d.drawRFrame(x - 9, y + 11, 19, 19, 3);
  d.drawBox(x - 5, y + 15, 4, 5); d.drawBox(x + 1, y + 15, 4, 5);
  for (int i = 0; i < 3; ++i) {
    int mx = i * 60 - int((now / 80) % 60);
    landscapeLine(d, mx - 24, 55, mx, 32 + i % 2 * 7);
    landscapeLine(d, mx, 32 + i % 2 * 7, mx + 25, 55);
  }
  d.drawHLine(0, 57, 128);
  for (int i = 0; i < 9; ++i) d.drawPixel((i * 19 - int(now / 22 % 19) + 171) % 128, 60 + i % 3);
}

void nightCity(U8G2& d, uint32_t now) {
  for (int i = 0; i < 9; ++i) d.drawPixel((i * 17 + 6) % 128, 4 + (i * 13) % 23);
  int offset = (now / 28) % 22;
  for (int i = 0; i < 6; ++i) {
    int x = i * 25 - offset, h = 13 + (i * 17) % 23;
    d.drawBox(x, 52 - h, 19, h);
    for (int row = 0; row < h / 7; ++row)
      for (int col = 0; col < 2; ++col)
        if ((i + row * 3 + col * 5) % 3 != 0) d.drawPixel(x + 4 + col * 8, 56 - h + row * 7);
  }
  d.drawHLine(0, 54, 128);
  for (int lane = 0; lane < 2; ++lane) {
    int x = (now / (lane ? 22 : 34) + lane * 67) % 154 - 22;
    int y = lane ? 59 : 55;
    int width = lane ? 15 : 24;
    d.drawRFrame(x, y, width, 5, 1);
    d.drawDisc(x + width, y + 3, 1);
    d.drawPixel(x + width - 4, y + 1);
  }
  for (int x = 4 - int(now / 19 % 16); x < 128; x += 16) {
    d.drawVLine(x, 54, 10); d.drawDisc(x, 54, 2);
  }
}

void rocket(U8G2& d, uint32_t now) {
  for (int i = 0; i < 23; ++i) {
    int x = (i * 43 + 11) % 128;
    int y = (i * 19 + int(now / (12 + i % 5)) * (1 + i % 3)) % 64;
    d.drawPixel(x, y);
  }
  int x = 64 + roundf(9 * sinf(now * 0.001f));
  int y = 35 - int((now / 55) % 27);
  d.drawTriangle(x, y - 11, x - 7, y + 5, x + 7, y + 5);
  d.drawBox(x - 7, y, 14, 14);
  d.drawTriangle(x - 7, y + 8, x - 12, y + 16, x - 5, y + 13);
  d.drawTriangle(x + 7, y + 8, x + 12, y + 16, x + 5, y + 13);
  d.drawCircle(x, y - 2, 3);
  d.drawLine(x - 3, y + 13, x - 2, y + 19 + (now / 45) % 5);
  d.drawLine(x + 3, y + 13, x + 2, y + 19 + (now / 45 + 2) % 5);
  d.drawPixel(x + 13, y + 2); d.drawPixel(x - 14, y + 6);
}

void bicycle(U8G2& d, uint32_t now) {
  int x = 64 + roundf(3 * sinf(now * 0.003f));
  int y = 39 + roundf(2 * sinf(now * 0.006f));
  int phase = (now / 65) % 4;
  for (int wheel : {x - 20, x + 20}) {
    d.drawCircle(wheel, y + 14, 8);
    d.drawLine(wheel - 6, y + 11, wheel + 6, y + 17);
    d.drawLine(wheel + 6, y + 11, wheel - 6, y + 17);
    if (phase & 1) d.drawLine(wheel, y + 6, wheel, y + 22);
  }
  d.drawLine(x - 20, y + 14, x - 5, y + 14);
  d.drawLine(x - 5, y + 14, x + 1, y + 2);
  d.drawLine(x + 1, y + 2, x + 20, y + 14);
  d.drawLine(x + 20, y + 14, x - 5, y + 14);
  d.drawLine(x + 1, y + 2, x + 7, y + 2);
  d.drawLine(x - 5, y + 14, x - 9, y + 1);
  d.drawDisc(x, y - 13, 5);
  d.drawLine(x, y - 8, x + 2, y + 1);
  d.drawLine(x + 2, y - 3, x + 11, y);
  d.drawLine(x + 2, y + 1, x - 6, y + 9);
  d.drawLine(x - 6, y + 9, x + (phase < 2 ? 5 : -5), y + 17);
  for (int i = 0; i < 5; ++i) {
    int tree = (i * 37 - int(now / 30 % 37) + 185) % 145 - 8;
    d.drawVLine(tree, 42, 13);
    d.drawTriangle(tree - 5, 43, tree + 5, 43, tree, 35);
  }
  for (int i = 0; i < 8; ++i) d.drawPixel((i * 23 - int(now / 12 % 23) + 184) % 128, 59 + i % 3);
  d.drawHLine(0, 58, 128);
}

void lighthouse(U8G2& d, uint32_t now) {
  float angle = (now % 3200) * 0.0019635f;
  int beamX = 42 + roundf(38 * cosf(angle)), beamY = 13 + roundf(17 * sinf(angle));
  landscapeLine(d, 47, 20, beamX, beamY);
  landscapeLine(d, 47, 20, beamX + 10, beamY + 3);
  for (int i = 0; i < 8; ++i) d.drawPixel((i * 21 + 3) % 128, 4 + i * 3);
  d.drawBox(39, 31, 17, 26);
  d.drawTriangle(37, 31, 47, 25, 58, 31);
  d.drawFrame(43, 27, 9, 5);
  d.drawDisc(47, 29, 2);
  d.drawHLine(34, 58, 29);
  for (int i = 0; i < 4; ++i) {
    int x = (i * 39 - int(now / 38 % 39) + 156) % 156 - 14;
    landscapeLine(d, x, 49 + i % 2 * 6, x + 18, 49 + i % 2 * 6);
    d.drawPixel(x + 8, 47 + i % 2 * 6);
  }
  d.drawTriangle(0, 60, 22, 53, 42, 61);
  d.drawTriangle(75, 61, 101, 54, 127, 61);
}

void rain(U8G2& d, uint32_t now, int x, int y, int w, int h) {
  d.drawRFrame(x, y, w, h, 3);
  int lanes = w < 48 ? 2 : 6;
  for (int i = 0; i < lanes; ++i) {
    int cx = x + (2 * i + 1) * w / (2 * lanes);
    int phase = (now / 22 + i * 31) % 120;
    int meet = y + h / 3;
    if (phase < 70) {
      int gap = 1 + (69 - phase) * 4 / 69;
      int top = y + 3 + (meet - y - 3) * phase / 70;
      d.drawDisc(cx - gap, top, 1);
      d.drawDisc(cx + gap, meet, 1);
    } else {
      int t = phase - 70;
      int drop = meet + (h - h / 3 - 4) * t * t / (49 * 49);
      d.drawVLine(cx, drop - 3, 4);
      d.drawDisc(cx, drop, 2);
    }
  }
}

struct Fish { float x, y; int dir; };
static Fish fish[2];
static uint32_t tankTick, tankStarted;
static float pelletX, pelletY;
static bool feeding;

void startAquarium(uint32_t now) {
  fish[0] = {28, 22, 1}; fish[1] = {91, 39, -1};
  tankStarted = tankTick = now;
  feeding = false;
}
void feedFish(int x) {
  pelletX = x;
  pelletY = 4;
  feeding = true;
}
void aquarium(U8G2& d, uint32_t now) {
  float dt = fminf((now - tankTick) * 0.001f, 0.15f);
  uint32_t age = now - tankStarted;
  tankTick = now;
  if (feeding) pelletY = fminf(49, pelletY + 7 * dt);
  bool eaten = false;
  for (int i = 0; i < 2; ++i) {
    Fish& f = fish[i];
    int size = i ? 4 : 6;
    if (feeding) {
      float dx = pelletX - f.x, dy = pelletY - f.y;
      float dist = hypotf(dx, dy);
      if (fabsf(dx) > 1) f.dir = dx > 0 ? 1 : -1;
      float step = fminf(1, (i ? 42 : 30) * dt / fmaxf(1, dist));
      f.x += dx * step; f.y += dy * step;
      if (dist < size + 2) eaten = true;
    } else {
      f.x += f.dir * (i ? 25 : 13) * dt;
      if (f.x <= 14) { f.x = 14; f.dir = 1; }
      if (f.x >= 114) { f.x = 114; f.dir = -1; }
      float cruiseY = (i ? 38 : 23) + 4 * sinf((age % 4000) * 0.001571f + i);
      f.y += (cruiseY - f.y) * fminf(1, dt * 2);
    }
    int fx = lroundf(f.x), fy = lroundf(f.y), tail = fx - f.dir * (size + 5);
    int fin = 2 + (age / (i ? 130 : 190)) % 3;
    d.drawTriangle(fx - f.dir * (size - 1), fy, tail, fy - fin, tail, fy + fin);
    d.drawFilledEllipse(fx, fy, size + 1, size - 1);
    d.setDrawColor(0); d.drawPixel(fx + f.dir * (size - 2), fy - 1); d.setDrawColor(1);
  }
  if (eaten) feeding = false;
  if (feeding) d.drawBox(lroundf(pelletX), lroundf(pelletY), 2, 2);
  for (int i = 0; i < 5; ++i) {
    int x = 6 + i * 26, sway = lroundf(3 * sinf((age % 3600) * 0.001745f + i));
    d.drawLine(x, 63, x - sway, 56); d.drawLine(x - sway, 56, x + sway, 50 + i % 3);
    d.drawCircle(x + 6 + sway / 2, 57 - (age / 85 + i * 14) % 55, 1 + i % 2);
  }
}

// Each row is a five-bit glyph. Two independently drawn halves meet at the hinge.
static const uint8_t numbers[10][8] = {
  {14,17,19,21,21,25,17,14}, {4,12,4,4,4,4,4,14},
  {14,17,1,2,4,8,16,31}, {30,1,1,14,1,1,1,30},
  {2,6,10,18,31,2,2,2}, {31,16,16,30,1,1,17,14},
  {6,8,16,30,17,17,17,14}, {31,1,2,2,4,4,8,8},
  {14,17,17,14,17,17,17,14}, {14,17,17,15,1,1,2,12}
};
static int clockMinute, oldMinute;
static uint32_t changedAt;
void startFlipClock() { clockMinute = oldMinute = -2; }

static void digitHalf(U8G2& d, int digit, int x, bool top, int height) {
  if (!height) return;
  int y = top ? 31 - height : 33;
  for (int row = 0; row < height; ++row) {
    uint8_t bits = numbers[digit][(top ? 0 : 4) + row * 4 / height];
    for (int col = 0; col < 5; ++col)
      if (bits & (16 >> col)) d.drawHLine(x + 4 + 3 * col, y + row, 3);
  }
}
static int clockDigit(int minute, int index) {
  int hour = minute / 60 % 12;
  if (!hour) hour = 12;
  int value = index < 2 ? hour : minute % 60;
  return index % 2 ? value % 10 : value / 10;
}
bool flipClock(U8G2& d, uint32_t now, int minuteOfDay) {
  if (minuteOfDay != clockMinute) {
    bool tick = clockMinute >= 0 && minuteOfDay == (clockMinute + 1) % 1440;
    oldMinute = tick ? clockMinute : minuteOfDay;
    clockMinute = minuteOfDay;
    changedAt = now;
  } else if (oldMinute == clockMinute) return false;
  d.clearBuffer();
  d.setFont(u8g2_font_6x12_tr);
  if (clockMinute < 0) { d.drawStr(12, 36, "Syncing NTP time"); return true; }
  for (int i = 0; i < 4; ++i) {
    int x = 7 + 26 * i + (i >= 2 ? 10 : 0);
    int before = clockDigit(oldMinute, i), after = clockDigit(clockMinute, i);
    int age = int(now - changedAt) - (3 - i) * 85;
    d.drawRFrame(x, 12, 23, 40, 3);
    if (before == after || age >= 400 || age < 0) {
      int digit = age < 0 ? before : after;
      digitHalf(d, digit, x, true, 16); digitHalf(d, digit, x, false, 16);
    } else {
      digitHalf(d, after, x, true, 16); digitHalf(d, before, x, false, 16);
      bool top = age < 200;
      int h = top ? 16 - age * 16 / 200 : (age - 200) * 16 / 200;
      if (h) {
        int y = top ? 31 - h : 33;
        d.setDrawColor(0); d.drawBox(x + 1, y, 21, h); d.setDrawColor(1);
        digitHalf(d, top ? before : after, x, top, h);
        d.drawHLine(x + 1, top ? y : y + h - 1, 21);
      }
    }
  }
  d.drawBox(62, 25, 3, 3); d.drawBox(62, 37, 3, 3);
  d.drawStr(58, 63, clockMinute < 720 ? "AM" : "PM");
  if (now - changedAt >= 655) oldMinute = clockMinute;
  return true;
}

enum Flight { DESCENT, LANDED, CRASHED };
static Flight flight;
static float altitude, speed, fuel, burn;
static uint32_t flightTick;
void startLander(uint32_t now) {
  flight = DESCENT; flightTick = now;
  altitude = 39; speed = 1; fuel = 3.5f; burn = 0;
}
void thrust() { if (flight == DESCENT && fuel > 0) burn = 0.48f; }
void lander(U8G2& d, uint32_t now) {
  float dt = fminf((now - flightTick) * 0.001f, 0.12f);
  flightTick = now;
  if (flight == DESCENT) {
    float powered = fminf(dt, fminf(burn, fuel));
    fuel -= powered; burn -= powered;
    speed += 3.8f * dt - 18 * powered;
    altitude -= speed * dt;
    if (altitude > 41) { altitude = 41; speed = fmaxf(0, speed); }
    if (altitude <= 0) { altitude = 0; flight = speed <= 7 ? LANDED : CRASHED; burn = 0; }
  }
  d.setFont(u8g2_font_6x12_tr);
  if (flight == DESCENT) {
    char stats[24];
    snprintf(stats, sizeof(stats), "Fuel %d%%", int(fuel * 100 / 3.5f));
    d.drawStr(2, 10, stats);
    snprintf(stats, sizeof(stats), "V %d", int(roundf(speed))); d.drawStr(98, 10, stats);
  } else d.drawStr(3, 10, flight == LANDED ? "Soft landing!" : "Hard landing!");
  d.drawLine(0, 61, 22, 53); d.drawLine(22, 53, 42, 58); d.drawHLine(42, 58, 45);
  d.drawLine(86, 58, 103, 54); d.drawLine(103, 54, 127, 62);
  int y = 58 - lroundf(altitude) - 7;
  d.drawRFrame(58, y - 5, 13, 9, 3);
  d.drawFrame(62, y - 3, 5, 4);
  d.drawLine(60, y + 3, 54, y + 7); d.drawHLine(52, y + 7, 5);
  d.drawLine(69, y + 3, 75, y + 7); d.drawHLine(73, y + 7, 5);
  if (burn > 0 && fuel > 0)
    d.drawTriangle(61, y + 4, 67, y + 4, 64, y + 8 + (now / 70) % 3);
  if (altitude < 12 && (flight == DESCENT || flight == CRASHED)) {
    for (int i = 0; i < 8; i++) {
      int spread = (now / 45 + i * 5) % 22;
      d.drawPixel(64 + (i % 2 ? 1 : -1) * (9 + spread), 57 - spread % 5);
    }
  }
}
}
