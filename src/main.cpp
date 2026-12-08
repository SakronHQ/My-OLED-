#include <Arduino.h>
#include <Wire.h>
#include <U8g2lib.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <time.h>
#include "web_ui.h"
#include "desk_scenes.h"
#if __has_include("wifi_local.h")
#include "wifi_local.h"
#else
#error "Copy src/wifi_local.example.h to src/wifi_local.h and configure Wi-Fi"
#endif

// ponytail: U8g2 handles SH1106 1.3" OLED natively. If display is SSD1306, swap SH1106 -> SSD1306.
U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, /* reset=*/U8X8_PIN_NONE);
WebServer server(80);

enum Mood {
  NORMAL, HAPPY, ANGRY, SURPRISED, SLEEPY, LOVE, DIZZY, WINK, SAD, SUSPICIOUS, SCAN,
  DEAD, STAR, MONEY, COOL, BLUSH, CRY, SHOCK, ERR_GLITCH, CHARGE, FOCUS, SILLY, EVIL, RADAR,
  FIREFLY, APERTURE, GIGGLE, HELLO_WAVE, LOOKOUT, MOOD_COUNT
};
enum DisplayMode { MODE_EYES, MODE_GIF, MODE_CLOCK, MODE_ACLOCK, MODE_WEATHER, MODE_TEXT, MODE_TIMER, MODE_STOPWATCH, MODE_FX, MODE_SNAKE, MODE_EQ, MODE_SYS, MODE_PET, MODE_DINO, MODE_HUD, MODE_MEDIA, MODE_CRYPTO, MODE_PONG, MODE_LIVE, MODE_PLAYLIST, MODE_FLIP_CLOCK, MODE_AQUARIUM, MODE_LANDER };

DisplayMode displayMode = MODE_EYES;
bool autoMood = true;
Mood mood = NORMAL;

String bannerText = "Hello!";
bool bannerScroll = true;
int scrollX = 128;
uint16_t gifSpeedPct = 100;
unsigned long pomoEnd = 0, pomoTotal = 1, pomoPausedRemaining = 0;
unsigned long stopwatchStarted = 0, stopwatchElapsed = 0;
unsigned long nextClockDraw = 0, nextTimerDraw = 0, nextTextDraw = 0, nextFxDraw = 0;

// Screensaver scenes: Matrix, Stars, DVD, Cube, Train, Rain, Boat, Cable Car,
// City, Rocket, Bicycle, Lighthouse.
uint8_t fxType = 0;
uint8_t matY[16];
int8_t starX[24], starY[24], starZ[24];
int dvdX = 20, dvdY = 16, dvdVx = 2, dvdVy = 2;

// Snake state (32x16 grid, 4px cells)
int8_t snkX[64], snkY[64], snkLen = 4, snkDir = 0, foodX = 20, foodY = 8;
unsigned long nextSnk = 0;

// 16-band EQ heights (0..64)
uint8_t eqBars[16];

// PC System Monitor
uint8_t sysCpu = 0, sysRam = 0, cpuHist[32];

// Desktop Pet (Tamagotchi)
int8_t petHunger = 80, petHappy = 80;
bool petSleep = false;
enum PetSpecies { PET_DOG, PET_CAT, PET_RABBIT };
PetSpecies petSpecies = PET_DOG;
bool timerConfigured = false, timerPaused = false;
bool stopwatchConfigured = false, stopwatchRunning = false;
unsigned long petTick = 0, petReactUntil = 0;
const char* petMsg = "";

// Dino Jump game
float dinoY = 0, dinoVy = 0;
int cactX = 128, dinoScore = 0, dinoBest = 0;
unsigned long nextDino = 0;

// Khulna Weather Dashboard
struct DayFc { char day[4]; int8_t lo, hi; uint8_t ic; };
int8_t wTemp = 0, wFeels = 0;
uint8_t wHum = 0, wIcon = 0;
DayFc wFc[3] = { {"TUE",0,0,0}, {"WED",0,0,0}, {"THU",0,0,0} };
bool wReady = false;
bool raining = false;

// Now Playing Media
String npTitle = "No Track", npSub = "PC / Browser";
int npScrollX = 0;

// Crypto & USD->BDT
String crBtc = "0", crUsd = "0", crChg = "0%";
uint8_t crSpark[24];
bool crReady = false;

// Pong vs AI
float pongBx = 64, pongBy = 32, pongVx = 2.4f, pongVy = 1.6f;
int pongP1 = 24, pongP2 = 24, pongS1 = 0, pongS2 = 0;
unsigned long nextPong = 0;

// Smoothly interpolated eye state
float curX = 0, curY = 0, curH = 34, curW = 28;
float tgtX = 0, tgtY = 0, tgtH = 34, tgtW = 28;
unsigned long nextBlink = 2000, nextMove = 1200, nextMood = 6000;
bool blinking = false;
unsigned long moodStarted = 0;

// ponytail: fixed 60-frame RAM buffer (~60 KB) avoids LittleFS & heap fragmentation; max 60 frames/GIF.
constexpr int MAX_FRAMES = 60;
constexpr int FRAME_BYTES = 1026; // 2-byte delay + 1024-byte 128x64 XBM
uint8_t gifCount = 0;
uint16_t gifDelays[MAX_FRAMES];
uint8_t gifFrames[MAX_FRAMES][1024];
uint8_t gifIdx = 0;
unsigned long nextGifFrame = 0;

// Streaming upload state
uint8_t rxBuf[1 + MAX_FRAMES * FRAME_BYTES];
size_t rxLen = 0;
bool uploadComplete = false, uploadOverflow = false;
uint8_t liveFrame[1024];
bool liveDirty = true;
bool trackReady = false, companionTrack = false, nightMode = false, breakTimer = false;
unsigned long trackUpdated = 0;
uint8_t brightness = 200, eqPeak[16];
unsigned long peakAt[16], lastEq = 0, weatherUpdated = 0, playlistAt = 0;
DisplayMode playlistPage = MODE_CLOCK;

// XBM rows are packed on the sender so shaped text scrolls without a browser connection.
constexpr int RASTER_WIDTH = 1024, MEDIA_HEIGHT = 36;
uint8_t bannerPixels[RASTER_WIDTH / 8 * 64], mediaPixels[RASTER_WIDTH / 8 * MEDIA_HEIGHT];
int bannerWidth = 0, mediaWidth = 0;

bool snakeOccupies(int x, int y, int length) {
  for (int i = 0; i < length; i++)
    if (snkX[i] == x && snkY[i] == y) return true;
  return false;
}

void placeFood() {
  int cell = random(512);
  while (snakeOccupies(cell % 32, cell / 32, snkLen)) cell = (cell + 1) % 512;
  foodX = cell % 32;
  foodY = cell / 32;
}

int pendingDir = 0;
void resetSnake() {
  snkLen = 4;
  pendingDir = snkDir = 0;
  for (int i = 0; i < snkLen; i++) { snkX[i] = 10 - i; snkY[i] = 8; }
  placeFood();
}


static float lerpF(float a, float b, float t) { return a + (b - a) * t; }

// Closed-form damped spring keeps gaze timing consistent between I2C frames.
void springGaze(float& pos, float& velocity, float target, float dt) {
  float offset = pos - target, decay = expf(-12 * dt);
  float c = cosf(16 * dt), s = sinf(16 * dt);
  float amplitude = (velocity + 12 * offset) / 16;
  pos = target + decay * (offset * c + amplitude * s);
  velocity = decay * (velocity * c - (12 * amplitude + 16 * offset) * s);
}

void setMood(Mood m) {
  mood = m;
  moodStarted = millis();
  tgtW = (m == SURPRISED) ? 32 : 28;
  if (!blinking) tgtH = (m == SURPRISED) ? 42 : (m == SUSPICIOUS ? 14 : 34);
  if (m == HAPPY || m == ANGRY || m == LOVE || m == DIZZY || m == SCAN || m >= DEAD) { tgtX = 0; tgtY = 0; }
}

void drawStar(int cx, int cy, int r) {
  u8g2.drawTriangle(cx, cy - r, cx - r/3, cy, cx + r/3, cy);
  u8g2.drawTriangle(cx, cy + r, cx - r/3, cy, cx + r/3, cy);
  u8g2.drawTriangle(cx - r, cy, cx, cy - r/3, cx, cy + r/3);
  u8g2.drawTriangle(cx + r, cy, cx, cy - r/3, cx, cy + r/3);
}

void drawThickX(int cx, int cy, int s) {
  for (int d = -1; d <= 1; d++) {
    u8g2.drawLine(cx - s + d, cy - s, cx + s + d, cy + s);
    u8g2.drawLine(cx - s + d, cy + s, cx + s + d, cy - s);
  }
}

void drawHeart(int cx, int cy, int s) {
  u8g2.drawDisc(cx - s/2, cy - s/4, s/2);
  u8g2.drawDisc(cx + s/2, cy - s/4, s/2);
  u8g2.drawTriangle(cx - s, cy - s/8, cx + s, cy - s/8, cx, cy + s);
}

void drawLens(int x, int y, int pupilX, int pupilY) {
  u8g2.drawRBox(x - 15, y - 12, 30, 25, 8);
  u8g2.setDrawColor(0);
  u8g2.drawDisc(x + pupilX, y + pupilY, 6);
  u8g2.setDrawColor(1);
  u8g2.drawDisc(x + pupilX - 2, y + pupilY - 2, 1);
}

void drawRobotExpression(Mood m, int gazeX, int gazeY, unsigned long elapsed) {
  // Small head movements leave room at the edges for the firefly and the hand.
  int left = 40 + gazeX / 3, right = 85 + gazeX / 3, y = 32 + gazeY / 3;
  constexpr float turn = 6.2831853f;
  if (m == FIREFLY || m == LOOKOUT) {
    int dx = gazeX / 2, dy = gazeY / 2;
    if (m == FIREFLY) {
      float a = turn * (elapsed % 3600) / 3600;
      int flyX = 64 + roundf(48 * sinf(a)), flyY = 9 + roundf(5 * sinf(2 * a));
      drawStar(flyX, flyY, 3);
      int trailX = 64 + roundf(48 * sinf(a - 0.15f));
      u8g2.drawPixel(trailX, 9 + roundf(5 * sinf(2 * (a - 0.15f))));
      for (int x : {left, right}) drawLens(x, y, constrain((flyX - x) / 7, -7, 7), (flyY - y) / 5);
    } else {
      drawLens(left, y, dx, dy);
      drawLens(right, y, dx, dy);
    }
    u8g2.drawLine(59, y + 16, 63, y + 18);
    u8g2.drawLine(63, y + 18, 68, y + 16);
    return;
  }
  if (m == APERTURE) {
    float a = turn * (elapsed % 2800) / 2800;
    int opening = 7 + roundf(3 * cosf(a));
    for (int x : {left, right}) {
      u8g2.drawCircle(x, y, 16);
      u8g2.drawCircle(x, y, opening);
      for (int blade = 0; blade < 6; blade++) {
        float edge = blade * turn / 6 + 0.28f * sinf(a);
        u8g2.drawLine(x + roundf(15 * cosf(edge)), y + roundf(15 * sinf(edge)),
                      x + roundf(opening * cosf(edge + 0.9f)), y + roundf(opening * sinf(edge + 0.9f)));
      }
      u8g2.drawDisc(x - 1, y - 2, 1);
    }
    return;
  }
  if (m == GIGGLE) {
    unsigned long beat = elapsed % 1800;
    float bounce = beat < 960 ? fabsf(sinf(turn * beat / 640)) : 0;
    y -= roundf(5 * bounce);
    for (int x : {left, right}) {
      u8g2.drawTriangle(x - 13, y + 2, x, y - 8, x, y - 4);
      u8g2.drawTriangle(x, y - 8, x + 13, y + 2, x, y - 4);
      u8g2.drawLine(x - 11, y + 9, x - 8, y + 6);
      u8g2.drawLine(x - 6, y + 9, x - 3, y + 6);
    }
    int h = 4 + roundf(6 * bounce);
    u8g2.drawRBox(56, y + 11, 15, h, h / 2);
    return;
  }
  // A two-part arm waves about a fixed shoulder. The three fingertips
  // follow the wrist, then the hand rests between greetings.
  unsigned long beat = elapsed % 2600;
  float wave = beat < 1800 ? sinf(turn * beat / 600) : 0;
  drawLens(left - 5, y, 3, -1);
  drawLens(right - 9, y, 3, -1);
  int handX = 108 + roundf(8 * wave), handY = 32 + roundf(2 * wave * wave);
  u8g2.drawLine(91, 53, 103, 49);
  u8g2.drawLine(103, 49, handX, handY + 3);
  u8g2.drawCircle(103, 49, 2);
  u8g2.drawRBox(handX - 4, handY - 3, 9, 8, 3);
  for (int finger = -1; finger <= 1; finger++)
    u8g2.drawLine(handX + 3 * finger, handY - 2, handX + 4 * finger + roundf(2 * wave), handY - 8 + abs(finger));
}

void drawCube(unsigned long now) {
  constexpr float turn = 6.2831853f;
  float yaw = turn * (now % 5400) / 5400, pitch = turn * (now % 8400) / 8400;
  float cy = cosf(yaw), sy = sinf(yaw), cp = cosf(pitch), sp = sinf(pitch);
  int screenX[8], screenY[8];
  for (int i = 0; i < 8; i++) {
    float x = (i & 1) ? 14 : -14, y = (i & 2) ? 14 : -14, z = (i & 4) ? 14 : -14;
    float side = x * cy + z * sy, depth = z * cy - x * sy;
    float scale = 68 / (68 - (y * sp + depth * cp));
    screenX[i] = 64 + roundf(side * scale);
    screenY[i] = 32 + roundf((y * cp - depth * sp) * scale);
  }
  for (int i = 0; i < 8; i++) {
    for (int axis : {1, 2, 4}) {
      if (!(i & axis)) u8g2.drawLine(screenX[i], screenY[i], screenX[i | axis], screenY[i | axis]);
    }
  }
}

void paintEyes(float ox, float oy, float w, float h, Mood m) {
  u8g2.clearBuffer();
  int cxL = 40 + (int)ox, cxR = 88 + (int)ox, cy = 32 + (int)oy;
  int iw = max(4, (int)w), ih = max(2, (int)h), r = min(8, min(iw, ih) / 2);

  u8g2.setDrawColor(1);

  if (m >= FIREFLY && m < MOOD_COUNT) {
    drawRobotExpression(m, (int)ox, (int)oy, millis() - moodStarted);
    return;
  }
  if (m == LOVE) {
    int pulse = 13 + (int)(2.5f * sinf(millis() * 0.008f));
    drawHeart(cxL, cy, pulse);
    drawHeart(cxR, cy, pulse);
    return;
  }
  if (m == DIZZY) {
    float a = millis() * 0.008f;
    int dxL = (int)(5 * cosf(a)), dyL = (int)(5 * sinf(a));
    int dxR = (int)(5 * cosf(-a)), dyR = (int)(5 * sinf(-a));
    u8g2.drawCircle(cxL, cy, 14);
    u8g2.drawCircle(cxR, cy, 14);
    u8g2.drawDisc(cxL + dxL, cy + dyL, 5);
    u8g2.drawDisc(cxR + dxR, cy + dyR, 5);
    return;
  }
  if (m == SCAN) {
    int sx = 64 + (int)(44 * sinf(millis() * 0.005f));
    u8g2.drawRFrame(16, 18, 96, 28, 6);
    u8g2.drawRBox(sx - 10, 22, 20, 20, 4);
    return;
  }
  if (m == DEAD) {
    drawThickX(cxL, cy, 11);
    drawThickX(cxR, cy, 11);
    return;
  }
  if (m == STAR) {
    int r1 = 13 + (int)(3 * sinf(millis() * 0.01f));
    drawStar(cxL, cy, r1);
    drawStar(cxR, cy, r1);
    return;
  }
  if (m == MONEY) {
    u8g2.setFont(u8g2_font_logisoso24_tf);
    u8g2.drawStr(cxL - 8, cy + 12, "$");
    u8g2.drawStr(cxR - 8, cy + 12, "$");
    return;
  }
  if (m == COOL) {
    // Pixel sunglasses with animated shine
    u8g2.drawBox(18, 20, 40, 22);
    u8g2.drawBox(70, 20, 40, 22);
    u8g2.drawBox(58, 22, 12, 5);
    u8g2.drawBox(10, 22, 8, 4);
    u8g2.drawBox(110, 22, 8, 4);
    int sh = (millis() / 35) % 44;
    u8g2.setDrawColor(0);
    if (sh < 36) {
      u8g2.drawLine(20 + sh, 20, 14 + sh, 41);
      u8g2.drawLine(72 + sh, 20, 66 + sh, 41);
    }
    u8g2.setDrawColor(1);
    return;
  }
  if (m == BLUSH) {
    u8g2.drawDisc(cxL, cy + 2, 13);
    u8g2.drawDisc(cxR, cy + 2, 13);
    u8g2.setDrawColor(0);
    u8g2.drawDisc(cxL, cy + 10, 13);
    u8g2.drawDisc(cxR, cy + 10, 13);
    u8g2.setDrawColor(1);
    for (int i = -1; i <= 1; i++) {
      u8g2.drawLine(22 + i*5, 44, 18 + i*5, 50);
      u8g2.drawLine(104 + i*5, 44, 100 + i*5, 50);
    }
    return;
  }
  if (m == CRY) {
    u8g2.drawRBox(cxL - 14, cy - 10, 28, 18, 5);
    u8g2.drawRBox(cxR - 14, cy - 10, 28, 18, 5);
    u8g2.setDrawColor(0);
    u8g2.drawTriangle(cxL - 15, cy - 11, cxL + 14, cy - 11, cxL - 15, cy - 1);
    u8g2.drawTriangle(cxR - 14, cy - 11, cxR + 15, cy - 11, cxR + 15, cy - 1);
    u8g2.setDrawColor(1);
    int ty = (millis() / 30) % 18;
    u8g2.drawDisc(cxL - 4, cy + 12 + ty, 3);
    u8g2.drawDisc(cxR + 4, cy + 12 + (ty + 9) % 18, 3);
    return;
  }
  if (m == SHOCK) {
    int jx = random(-2, 3), jy = random(-2, 3);
    u8g2.drawCircle(cxL, cy, 16);
    u8g2.drawCircle(cxR, cy, 16);
    u8g2.drawDisc(cxL + jx, cy + jy, 3);
    u8g2.drawDisc(cxR + jx, cy + jy, 3);
    return;
  }
  if (m == ERR_GLITCH) {
    int gx = random(-3, 4);
    u8g2.setFont(u8g2_font_ncenB14_tr);
    u8g2.drawStr(32 + gx, 36, "ERR!");
    for (int i = 0; i < 4; i++) u8g2.drawHLine(random(0, 80), random(0, 64), random(15, 45));
    return;
  }
  if (m == CHARGE) {
    int lvl = 1 + ((millis() / 350) % 4);
    u8g2.drawRFrame(cxL - 13, cy - 14, 26, 28, 3);
    u8g2.drawBox(cxL - 5, cy - 17, 10, 3);
    u8g2.drawRFrame(cxR - 13, cy - 14, 26, 28, 3);
    u8g2.drawBox(cxR - 5, cy - 17, 10, 3);
    for (int i = 0; i < lvl; i++) {
      u8g2.drawBox(cxL - 9, cy + 8 - i * 6, 18, 4);
      u8g2.drawBox(cxR - 9, cy + 8 - i * 6, 18, 4);
    }
    return;
  }
  if (m == FOCUS) {
    int s = 13 + (int)(2 * sinf(millis() * 0.01f));
    for (int x : {cxL, cxR}) {
      u8g2.drawCircle(x, cy, s);
      u8g2.drawHLine(x - s - 4, cy, 8); u8g2.drawHLine(x + s - 3, cy, 8);
      u8g2.drawVLine(x, cy - s - 4, 8); u8g2.drawVLine(x, cy + s - 3, 8);
      u8g2.drawDisc(x, cy, 3);
    }
    return;
  }
  if (m == SILLY) {
    int p = (int)(5 * sinf(millis() * 0.007f));
    u8g2.drawCircle(cxL, cy, 16); u8g2.drawDisc(cxL + p, cy - p/2, 5);
    u8g2.drawCircle(cxR, cy, 9);  u8g2.drawDisc(cxR - p/2, cy + p/2, 3);
    return;
  }
  if (m == EVIL) {
    u8g2.drawTriangle(cxL - 14, cy - 12, cxL + 14, cy + 2, cxL - 8, cy + 10);
    u8g2.drawTriangle(cxR + 14, cy - 12, cxR - 14, cy + 2, cxR + 8, cy + 10);
    u8g2.drawLine(46, 50, 64, 55); u8g2.drawLine(64, 55, 82, 50);
    return;
  }
  if (m == RADAR) {
    float a = millis() * 0.007f;
    for (int x : {cxL, cxR}) {
      u8g2.drawCircle(x, cy, 15);
      u8g2.drawCircle(x, cy, 7);
      u8g2.drawLine(x, cy, x + (int)(14 * cosf(a)), cy + (int)(14 * sinf(a)));
    }
    return;
  }

  u8g2.drawRBox(cxL - iw / 2, cy - ih / 2, iw, ih, r);
  if (m == WINK) {
    u8g2.drawRBox(cxR - iw / 2, cy + 2, iw, 5, 2);
  } else {
    u8g2.drawRBox(cxR - iw / 2, cy - ih / 2, iw, ih, r);
  }

  u8g2.setDrawColor(0);
  if (m == HAPPY && ih > 10) {
    u8g2.drawDisc(cxL, cy + ih / 2 + 4, iw / 2 + 2);
    u8g2.drawDisc(cxR, cy + ih / 2 + 4, iw / 2 + 2);
  } else if (m == ANGRY && ih > 10) {
    u8g2.drawTriangle(cxL - iw / 2, cy - ih / 2, cxL + iw / 2 + 2, cy - ih / 2, cxL + iw / 2 + 2, cy - ih / 2 + 12);
    u8g2.drawTriangle(cxR + iw / 2, cy - ih / 2, cxR - iw / 2 - 2, cy - ih / 2, cxR - iw / 2 - 2, cy - ih / 2 + 12);
  } else if (m == SAD && ih > 10) {
    u8g2.drawTriangle(cxL - iw / 2 - 2, cy - ih / 2, cxL + iw / 2, cy - ih / 2, cxL - iw / 2 - 2, cy - ih / 2 + 12);
    u8g2.drawTriangle(cxR - iw / 2, cy - ih / 2, cxR + iw / 2 + 2, cy - ih / 2, cxR + iw / 2 + 2, cy - ih / 2 + 12);
  } else if (m == SLEEPY && ih > 8) {
    u8g2.drawBox(cxL - iw / 2 - 1, cy - ih / 2 - 1, iw + 2, ih / 2);
    u8g2.drawBox(cxR - iw / 2 - 1, cy - ih / 2 - 1, iw + 2, ih / 2);
  }
  u8g2.setDrawColor(1);
}

void drawEyes(float ox, float oy, float w, float h, Mood m) {
  paintEyes(ox, oy, w, h, m);
  int cy = 32 + (int)oy;
  float openH = m == SURPRISED ? 42 : (m == SUSPICIOUS ? 14 : 34);
  float closure = constrain((openH - h) / (openH - 2), 0.0f, 1.0f);
  if (closure > 0.02f) {
    int gap = roundf(32 * (1 - closure));
    u8g2.setDrawColor(0);
    if (cy > gap) u8g2.drawBox(0, 0, 128, cy - gap);
    if (cy + gap < 64) u8g2.drawBox(0, cy + gap, 128, 64 - cy - gap);
    u8g2.setDrawColor(1);
    if (gap < 5) {
      u8g2.drawHLine(28 + (int)ox, cy, 24);
      u8g2.drawHLine(76 + (int)ox, cy, 24);
    }
  }
  u8g2.sendBuffer();
}

void drawWrappedText(const String& txt) {
  const bool small = txt.length() > 36;
  u8g2.setFont(small ? u8g2_font_6x12_tr : u8g2_font_7x14_tr);
  int lineH = small ? 14 : 16;
  int maxChars = small ? 21 : 18;

  String lines[4];
  int nLines = 0, pos = 0;
  while (pos < (int)txt.length() && nLines < 4) {
    int end = min((int)txt.length(), pos + maxChars);
    if (end < (int)txt.length()) {
      int sp = txt.lastIndexOf(' ', end);
      if (sp > pos) end = sp;
    }
    lines[nLines] = txt.substring(pos, end);
    lines[nLines].trim();
    nLines++;
    pos = end;
    while (pos < (int)txt.length() && txt[pos] == ' ') pos++;
  }

  int startY = (64 - nLines * lineH) / 2 + (small ? 10 : 12);
  for (int i = 0; i < nLines; i++) {
    int w = u8g2.getStrWidth(lines[i].c_str());
    u8g2.drawStr(max(0, (128 - w) / 2), startY + i * lineH, lines[i].c_str());
  }
}

void drawSun(int cx, int cy, int r) {
  u8g2.drawCircle(cx, cy, r);
  for (int a = 0; a < 8; a++) {
    float rad = a * 0.7854f;
    u8g2.drawLine(cx + (int)((r+2)*cosf(rad)), cy + (int)((r+2)*sinf(rad)),
                  cx + (int)((r+4)*cosf(rad)), cy + (int)((r+4)*sinf(rad)));
  }
}

void drawCloud(int cx, int cy, int s) {
  u8g2.drawCircle(cx - s/2, cy + 1, s/2);
  u8g2.drawCircle(cx, cy - s/4, s*2/3);
  u8g2.drawCircle(cx + s/2, cy + 1, s/2);
  u8g2.setDrawColor(0);
  u8g2.drawBox(cx - s, cy, s*2, s);
  u8g2.setDrawColor(1);
  u8g2.drawHLine(cx - s/2, cy + s/2, s);
  u8g2.drawPixel(cx - s, cy + 2);
}

void drawWeatherIcon(int cx, int cy, uint8_t ic, bool big) {
  int r = big ? 7 : 4;
  int s = big ? 10 : 6;
  if (ic == 0) drawSun(cx, cy, r);
  else if (ic == 1) { drawSun(cx + s/2, cy - s/2, r - 2); drawCloud(cx - 2, cy + 2, s); }
  else if (ic == 2) drawCloud(cx, cy, s);
  else {
    drawCloud(cx, cy - 2, s);
    for (int i = -1; i <= 1; i++) u8g2.drawLine(cx + i*4, cy + s/2 + 2, cx + i*4 - 2, cy + s/2 + 5);
  }
}

// Validate the entire multipart file before replacing anything on screen.
void receiveUpload() {
  HTTPUpload& up = server.upload();
  if (up.status == UPLOAD_FILE_START) {
    rxLen = 0;
    uploadComplete = uploadOverflow = false;
  } else if (up.status == UPLOAD_FILE_WRITE) {
    if (up.currentSize > sizeof(rxBuf) - rxLen) uploadOverflow = true;
    if (!uploadOverflow) {
      memcpy(rxBuf + rxLen, up.buf, up.currentSize);
      rxLen += up.currentSize;
    }
  } else if (up.status == UPLOAD_FILE_END) {
    uploadComplete = !uploadOverflow && rxLen == up.totalSize;
  } else if (up.status == UPLOAD_FILE_ABORTED) {
    uploadComplete = false;
  }
}

bool takeUpload() {
  bool ready = uploadComplete;
  uploadComplete = false;
  return ready;
}

void finishRaster() {
  bool media = server.arg("kind") == "media";
  bool banner = server.arg("kind") == "banner";
  int w = server.arg("w").toInt();
  int h = media ? MEDIA_HEIGHT : 64;
  if (!takeUpload() || (!banner && !media) || w < 1 || w > RASTER_WIDTH ||
      rxLen != size_t((w + 7) / 8 * h)) {
    server.send(400, "text/plain", "Invalid text bitmap");
    return;
  }
  if (media) {
    memcpy(mediaPixels, rxBuf, rxLen);
    mediaWidth = w;
    trackReady = true;
    companionTrack = server.hasArg("bg");
    trackUpdated = millis();
    npScrollX = 0;
    if (!server.hasArg("bg")) { displayMode = MODE_MEDIA; nextFxDraw = 0; }
  } else {
    memcpy(bannerPixels, rxBuf, rxLen);
    bannerWidth = w;
    bannerScroll = server.arg("s") != "0";
    scrollX = bannerScroll ? 128 : 0;
    displayMode = MODE_TEXT;
    nextTextDraw = 0;
  }
  server.send(200, "text/plain", "OK");
}


void finishFrames() {
  bool live = server.uri() == "/live";
  int count = rxLen ? rxBuf[0] : 0;
  if (!takeUpload() || count < 1 || count > MAX_FRAMES ||
      rxLen != 1 + size_t(count) * FRAME_BYTES || (live && count != 1)) {
    server.send(400, "text/plain", "Invalid frame count or length");
    return;
  }
  if (live) {
    if (displayMode != MODE_LIVE) {
      server.send(409, "text/plain", "Stream ended");
      return;
    }
    memcpy(liveFrame, rxBuf + 3, sizeof(liveFrame));
    liveDirty = true;
  } else {
    for (int i = 0; i < count; i++) {
      const uint8_t* frame = rxBuf + 1 + i * FRAME_BYTES;
      gifDelays[i] = frame[0] | (frame[1] << 8);
      memcpy(gifFrames[i], frame + 2, 1024);
    }
    gifCount = count;
    gifIdx = 0;
    nextGifFrame = millis();
    displayMode = MODE_GIF;
  }
  server.send(200, "text/plain", "OK");
}

void serviceWiFi() {
  static unsigned long checked = 0;
  if (millis() - checked < 250) return;
  checked = millis();
  static IPAddress previousIP;
  static bool mdns = false;
  static unsigned long lastAttempt = 0;
  IPAddress ip = WiFi.status() == WL_CONNECTED ? WiFi.localIP() : IPAddress();
  if (ip != previousIP) {
    if (mdns) MDNS.end();
    mdns = false;
    previousIP = ip;
    if (ip != IPAddress()) {
      configTime(6 * 3600, 0, "pool.ntp.org", "time.nist.gov");
      mdns = MDNS.begin("oled");
      lastAttempt = millis();
    }
  }
  if (millis() - lastAttempt >= 15000) {
    lastAttempt = millis();
    if (ip == IPAddress()) WiFi.reconnect();
    else if (!mdns) mdns = MDNS.begin("oled");
  }
}

void updateContrast(bool force) {
  static unsigned long checked = 0;
  static int previous = -1;
  if (!force && millis() - checked < 1000) return;
  checked = millis();
  int value = brightness;
  if (nightMode) {
    time_t utc = time(nullptr);
    struct tm local;
    if (utc > 1609459200 && localtime_r(&utc, &local) &&
        (local.tm_hour >= 22 || local.tm_hour < 7)) value = min(value, 24);
  }
  if (previous != value) { u8g2.setContrast(value); previous = value; }
}

DisplayMode activePage(unsigned long now) {
  if (displayMode != MODE_PLAYLIST) return displayMode;
  if (now - playlistAt >= 10000 ||
      (playlistPage == MODE_MEDIA && !trackReady)) {
    playlistAt = now;
    if (playlistPage == MODE_CLOCK && wReady) playlistPage = MODE_WEATHER;
    else if (playlistPage != MODE_MEDIA && trackReady) playlistPage = MODE_MEDIA;
    else playlistPage = MODE_CLOCK;
    nextClockDraw = nextFxDraw = 0;
  }
  return playlistPage;
}

void setup() {
  Wire.begin(8, 9); // SDA = 8, SCL = 9
  Wire.setClock(400000);
  u8g2.begin();
  u8g2.setDrawColor(1);

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(OLED_WIFI_SSID, OLED_WIFI_PASSWORD);
  WiFi.setTxPower(WIFI_POWER_11dBm); // ponytail: prevents USB brownout on ESP32-S3

  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x12_tr);
  u8g2.drawStr(0, 24, "Connecting Wi-Fi...");
  u8g2.sendBuffer();

  unsigned long t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 15000) {
    delay(250);
  }

  u8g2.clearBuffer();
  if (WiFi.status() == WL_CONNECTED) {
    serviceWiFi();
    String ip = WiFi.localIP().toString();
    u8g2.drawStr(0, 20, "WiFi Connected!");
    u8g2.drawStr(0, 38, ("http://" + ip).c_str());
    u8g2.drawStr(0, 56, "http://oled.local");
  } else {
    u8g2.drawStr(0, 32, "WiFi Failed!");
  }
  u8g2.sendBuffer();
  delay(4000);

  for (int i = 0; i < 16; i++) matY[i] = random(0, 64);
  for (int i = 0; i < 24; i++) { starX[i] = random(-64, 64); starY[i] = random(-32, 32); starZ[i] = random(1, 32); }

  server.on("/", HTTP_GET, []() { server.send_P(200, "text/html", INDEX_HTML); });
  server.on("/mode", HTTP_GET, []() {
    String m = server.arg("m");
    if (m == "playlist") {
      playlistPage = MODE_CLOCK;
      playlistAt = millis();
      displayMode = MODE_PLAYLIST;
      nextClockDraw = 0;
    } else if (m == "live") {
      memset(liveFrame, 0, sizeof(liveFrame));
      liveDirty = true;
      displayMode = MODE_LIVE;
    } else if (m == "sys") {
      displayMode = MODE_SYS;
      nextFxDraw = 0;
    } else if (m == "gif") {
      if (gifCount > 0) { displayMode = MODE_GIF; nextGifFrame = 0; }
      else { bannerWidth = 0; bannerText = "Upload photo/GIF!"; bannerScroll = false; displayMode = MODE_TEXT; }
    } else if (m == "clock") {
      displayMode = MODE_CLOCK; nextClockDraw = 0;
    } else if (m == "flipclock") {
      desk::startFlipClock(); displayMode = MODE_FLIP_CLOCK; nextClockDraw = millis();
    } else if (m == "aclock") {
      displayMode = MODE_ACLOCK; nextClockDraw = 0;
    } else if (m == "weather") {
      displayMode = MODE_WEATHER; nextClockDraw = 0;
    } else if (m == "hud") {
      displayMode = MODE_HUD; nextClockDraw = 0;
    } else if (m == "media") {
      displayMode = MODE_MEDIA; nextFxDraw = 0;
    } else if (m == "crypto") {
      displayMode = MODE_CRYPTO; nextClockDraw = 0;
    } else if (m == "eq") {
      memset(eqBars, 0, sizeof(eqBars));
      memset(eqPeak, 0, sizeof(eqPeak));
      nextFxDraw = 0;
      displayMode = MODE_EQ;
    } else if (m == "eyes") {
      displayMode = MODE_EYES;
    } else {
      server.send(400, "text/plain", "Unknown mode");
      return;
    }
    server.send(200, "text/plain", "OK");
  });
  server.on("/fx", HTTP_GET, []() {
    fxType = constrain(server.arg("t").toInt(), 0, 11);
    displayMode = MODE_FX;
    nextFxDraw = 0;
    server.send(200, "text/plain", "OK");
  });
  server.on("/snake", HTTP_GET, []() {
    resetSnake();
    displayMode = MODE_SNAKE;
    nextSnk = 0;
    server.send(200, "text/plain", "OK");
  });
  server.on("/aquarium", HTTP_GET, []() {
    desk::startAquarium(millis());
    displayMode = MODE_AQUARIUM; nextFxDraw = millis();
    server.send(200, "text/plain", "OK");
  });
  server.on("/feedfish", HTTP_GET, []() {
    if (displayMode != MODE_AQUARIUM) { server.send(409, "text/plain", "Aquarium ended"); return; }
    desk::feedFish(random(18, 110));
    server.send(200, "text/plain", "OK");
  });
  server.on("/lander", HTTP_GET, []() {
    desk::startLander(millis());
    displayMode = MODE_LANDER; nextFxDraw = millis();
    server.send(200, "text/plain", "OK");
  });
  server.on("/thrust", HTTP_GET, []() {
    if (displayMode != MODE_LANDER) { server.send(409, "text/plain", "Lander ended"); return; }
    desk::thrust();
    server.send(200, "text/plain", "OK");
  });
  server.on("/dir", HTTP_GET, []() {
    int d = constrain(server.arg("d").toInt(), 0, 3);
    if (displayMode == MODE_PONG) {
      if (d == 3) pongP1 = max(10, pongP1 - 7);
      if (d == 1) pongP1 = min(46, pongP1 + 7);
    } else if (displayMode == MODE_SNAKE && (d ^ snkDir) != 2) {
      pendingDir = d;
    }
    server.send(200, "text/plain", "OK");
  });
  server.on("/eq", HTTP_GET, []() {
    if (displayMode != MODE_EQ) {
      server.send(409, "text/plain", "EQ ended");
      return;
    }
    lastEq = millis();
    String v = server.arg("v");
    int idx = 0, start = 0;
    while (idx < 16 && start < (int)v.length()) {
      int comma = v.indexOf(',', start);
      if (comma < 0) comma = v.length();
      eqBars[idx++] = constrain(v.substring(start, comma).toInt(), 0, 64);
      start = comma + 1;
    }
    server.send(200, "text/plain", "OK");
  });
  server.on("/text", HTTP_GET, []() {
    bannerWidth = 0;
    bannerText = server.arg("t");
    if (bannerText.length() == 0) bannerText = "Hello!";
    bannerScroll = server.arg("s") != "0";
    scrollX = 128;
    displayMode = MODE_TEXT;
    nextTextDraw = 0;
    server.send(200, "text/plain", "OK");
  });
  server.on("/timer", HTTP_GET, []() {
    unsigned long mins = constrain(server.arg("m").toInt(), 1L, 1440L);
    breakTimer = server.arg("kind") == "break";
    pomoTotal = mins * 60000UL;
    pomoEnd = millis() + pomoTotal;
    pomoPausedRemaining = pomoTotal;
    timerConfigured = true;
    timerPaused = false;
    displayMode = MODE_TIMER;
    nextTimerDraw = 0;
    server.send(200, "text/plain", "OK");
  });
  server.on("/timerctl", HTTP_GET, []() {
    String action = server.arg("a");
    unsigned long now = millis();
    if (!timerConfigured) { server.send(409, "text/plain", "Start a countdown first"); return; }
    if (action == "pause" && !timerPaused && (long)(pomoEnd - now) > 0) {
      pomoPausedRemaining = pomoEnd - now;
      timerPaused = true;
    } else if (action == "resume" && timerPaused) {
      pomoEnd = now + pomoPausedRemaining;
      timerPaused = false;
    } else if (action == "reset") {
      pomoEnd = now + pomoTotal;
      pomoPausedRemaining = pomoTotal;
      timerPaused = false;
    } else if (action != "pause" && action != "resume" && action != "reset") {
      server.send(400, "text/plain", "Unknown countdown action");
      return;
    }
    if (action == "pause" || action == "resume" || action == "reset") {
      displayMode = MODE_TIMER;
      nextTimerDraw = 0;
    }
    server.send(200, "text/plain", "OK");
  });
  server.on("/stopwatch", HTTP_GET, []() {
    stopwatchElapsed = 0;
    stopwatchStarted = millis();
    stopwatchConfigured = true;
    stopwatchRunning = true;
    displayMode = MODE_STOPWATCH;
    nextTimerDraw = 0;
    server.send(200, "text/plain", "OK");
  });
  server.on("/stopwatchctl", HTTP_GET, []() {
    String action = server.arg("a");
    unsigned long now = millis();
    if (!stopwatchConfigured && action != "reset") {
      server.send(409, "text/plain", "Start the stopwatch first");
      return;
    }
    if (action == "pause" && stopwatchRunning) {
      stopwatchElapsed += now - stopwatchStarted;
      stopwatchRunning = false;
    } else if (action == "resume" && !stopwatchRunning) {
      stopwatchStarted = now;
      stopwatchRunning = true;
    } else if (action == "reset") {
      stopwatchElapsed = 0;
      stopwatchStarted = now;
      stopwatchConfigured = true;
      stopwatchRunning = true;
    } else if (action != "pause" && action != "resume" && action != "reset") {
      server.send(400, "text/plain", "Unknown stopwatch action");
      return;
    }
    displayMode = MODE_STOPWATCH;
    nextTimerDraw = 0;
    server.send(200, "text/plain", "OK");
  });
  server.on("/cfg", HTTP_GET, []() {
    if (server.hasArg("b")) brightness = constrain(server.arg("b").toInt(), 0, 255);
    if (server.hasArg("night")) nightMode = server.arg("night") == "1";
    updateContrast(true);
    if (server.hasArg("f")) u8g2.setFlipMode(server.arg("f").toInt() ? 1 : 0);
    if (server.hasArg("sp")) gifSpeedPct = constrain(server.arg("sp").toInt(), 25, 300);
    server.send(200, "text/plain", "OK");
  });
  server.on("/mood", HTTP_GET, []() {
    String v = server.arg("v");
    if (v == "auto") autoMood = true;
    else { autoMood = false; setMood((Mood)constrain(v.toInt(), 0, (int)MOOD_COUNT - 1)); }
    displayMode = MODE_EYES;
    server.send(200, "text/plain", "OK");
  });
  server.on("/look", HTTP_GET, []() {
    String d = server.arg("d");
    int x = 0, y = 0;
    if (d == "left") x = -14;
    else if (d == "right") x = 14;
    else if (d == "up") y = -8;
    else if (d == "down") y = 8;
    else if (d != "center") {
      server.send(400, "text/plain", "Unknown gaze direction");
      return;
    }
    autoMood = false;
    setMood(LOOKOUT);
    displayMode = MODE_EYES;
    tgtX = x; tgtY = y;
    nextMove = millis() + 3000;
    server.send(200, "text/plain", "OK");
  });
  server.on("/blink", HTTP_GET, []() {
    blinking = true;
    tgtH = 2;
    displayMode = MODE_EYES;
    server.send(200, "text/plain", "OK");
  });
  server.on("/gif", HTTP_POST, finishFrames, receiveUpload);
  server.on("/live", HTTP_POST, finishFrames, receiveUpload);
  server.on("/raster", HTTP_POST, finishRaster, receiveUpload);
  server.on("/sys", HTTP_GET, []() {
    sysCpu = constrain(server.arg("c").toInt(), 0, 100);
    sysRam = constrain(server.arg("r").toInt(), 0, 100);
    memmove(cpuHist, cpuHist + 1, 31);
    cpuHist[31] = sysCpu;
    server.send(200, "text/plain", "OK");
  });
  server.on("/pet", HTTP_GET, []() {
    String a = server.arg("a");
    if (a == "kind") {
      String kind = server.arg("v");
      if (kind == "dog") { petSpecies = PET_DOG; petMsg = "Woof!"; }
      else if (kind == "cat") { petSpecies = PET_CAT; petMsg = "Meow!"; }
      else if (kind == "rabbit") { petSpecies = PET_RABBIT; petMsg = "Hello!"; }
      else { server.send(400, "text/plain", "Unknown pet"); return; }
    } else if (a == "feed") { petHunger = min(100, petHunger + 25); petSleep = false; petMsg = "Yum!"; }
    else if (a == "play") { petHappy = min(100, petHappy + 20); petHunger = max(0, petHunger - 10); petSleep = false; petMsg = "Whee!"; }
    else if (a == "pet") { petHappy = min(100, petHappy + 25); petMsg = "<3"; }
    else if (a == "sleep") { petSleep = !petSleep; petMsg = petSleep ? "Zzz.." : "Awake!"; }
    petReactUntil = millis() + 2000;
    displayMode = MODE_PET;
    server.send(200, "text/plain", "OK");
  });
  server.on("/dino", HTTP_GET, []() {
    dinoY = 0; dinoVy = 0; cactX = 128; dinoScore = 0;
    displayMode = MODE_DINO; nextDino = 0;
    server.send(200, "text/plain", "OK");
  });
  server.on("/jump", HTTP_GET, []() {
    if (displayMode == MODE_DINO && dinoY <= 0.5f) dinoVy = 5.8f;
    server.send(200, "text/plain", "OK");
  });
  server.on("/weather", HTTP_GET, []() {
    wTemp = server.arg("t").toInt();
    wFeels = server.arg("f").toInt();
    wHum = server.arg("h").toInt();
    wIcon = server.arg("c").toInt();
    raining = server.arg("rain") == "1";
    for (int i = 0; i < 3; i++) {
      String d = server.arg("d" + String(i));
      int p1 = d.indexOf(','), p2 = d.indexOf(',', p1 + 1), p3 = d.indexOf(',', p2 + 1);
      if (p1 > 0 && p2 > p1 && p3 > p2) {
        d.substring(0, 3).toCharArray(wFc[i].day, 4);
        wFc[i].lo = d.substring(p1 + 1, p2).toInt();
        wFc[i].hi = d.substring(p2 + 1, p3).toInt();
        wFc[i].ic = d.substring(p3 + 1).toInt();
      }
    }
    weatherUpdated = millis();
    wReady = true;
    if (!server.hasArg("bg")) {
      displayMode = MODE_WEATHER;
      nextClockDraw = 0;
    }
    server.send(200, "text/plain", "OK");
  });
  server.on("/np", HTTP_GET, []() {
    mediaWidth = 0;
    companionTrack = server.hasArg("bg");
    trackUpdated = millis();
    trackReady = server.arg("t").length() > 0;
    npTitle = trackReady ? server.arg("t") : "No Track";
    npSub = server.arg("a");
    npScrollX = 0;
    if (!server.hasArg("bg")) { displayMode = MODE_MEDIA; nextFxDraw = 0; }
    server.send(200, "text/plain", "OK");
  });
  server.on("/crypto", HTTP_GET, []() {
    crBtc = server.arg("btc");
    crUsd = server.arg("usd");
    crChg = server.arg("chg");
    String sp = server.arg("sp");
    int idx = 0, st = 0;
    while (idx < 24 && st < (int)sp.length()) {
      int c = sp.indexOf(',', st); if (c < 0) c = sp.length();
      crSpark[idx++] = constrain(sp.substring(st, c).toInt(), 0, 26);
      st = c + 1;
    }
    crReady = true;
    displayMode = MODE_CRYPTO;
    nextClockDraw = 0;
    server.send(200, "text/plain", "OK");
  });
  server.on("/pong", HTTP_GET, []() {
    pongBx = 64; pongBy = 32; pongVx = 2.4f; pongVy = 1.6f;
    pongP1 = 24; pongP2 = 24; pongS1 = 0; pongS2 = 0;
    displayMode = MODE_PONG; nextPong = 0;
    server.send(200, "text/plain", "OK");
  });
  server.begin();
}

void loop() {
  serviceWiFi();
  server.handleClient();
  unsigned long now = millis();
  u8g2.setDrawColor(1);

  if (companionTrack && trackReady && now - trackUpdated >= 120000) {
    trackReady = false;
    mediaWidth = 0;
    npTitle = "No Track";
    npSub = "";
  }
  updateContrast(false);
  DisplayMode page = activePage(now);
  if (page == MODE_FLIP_CLOCK) {
    if ((int32_t)(now - nextClockDraw) >= 0) {
      struct tm local;
      int minute = getLocalTime(&local, 0) ? local.tm_hour * 60 + local.tm_min : -1;
      nextClockDraw = now + (minute < 0 ? 500 : 40);
      if (desk::flipClock(u8g2, now, minute)) u8g2.sendBuffer();
    }
    return;
  }
  if (page == MODE_AQUARIUM || page == MODE_LANDER) {
    if ((int32_t)(now - nextFxDraw) >= 0) {
      nextFxDraw = now + 40;
      u8g2.clearBuffer();
      if (page == MODE_AQUARIUM) desk::aquarium(u8g2, now);
      else desk::lander(u8g2, now);
      u8g2.sendBuffer();
    }
    return;
  }
  if (page == MODE_LIVE) {
    if (liveDirty) {
      u8g2.clearBuffer();
      u8g2.drawXBMP(0, 0, 128, 64, liveFrame);
      u8g2.sendBuffer();
      liveDirty = false;
    }
    return;
  }
  if (page == MODE_GIF && gifCount > 0) {
    if (now >= nextGifFrame) {
      u8g2.clearBuffer();
      u8g2.drawXBMP(0, 0, 128, 64, gifFrames[gifIdx]);
      u8g2.sendBuffer();
      uint32_t d = ((uint32_t)gifDelays[gifIdx] * 100) / gifSpeedPct;
      nextGifFrame = now + max((uint32_t)20, d);
      gifIdx = (gifIdx + 1) % gifCount;
    }
    return;
  }

  if (page == MODE_CLOCK) {
    if (now >= nextClockDraw) {
      nextClockDraw = now + 200;
      struct tm tmNow;
      u8g2.clearBuffer();
      if (getLocalTime(&tmNow, 0)) {
        char hm[8], ss[6], ampm[4], dBuf[18];
        strftime(hm, sizeof(hm), "%I:%M", &tmNow);
        strftime(ss, sizeof(ss), "%S", &tmNow);
        strftime(ampm, sizeof(ampm), "%p", &tmNow);
        strftime(dBuf, sizeof(dBuf), "%a %d %b", &tmNow);

        // Top bar: date + Khulna temp
        u8g2.setFont(u8g2_font_6x12_tr);
        u8g2.drawStr(2, 11, dBuf);
        if (wReady) {
          char tb[12];
          snprintf(tb, sizeof(tb), "%dC %d%%", wTemp, wHum);
          u8g2.drawStr(126 - u8g2.getStrWidth(tb), 11, tb);
        }
        u8g2.drawHLine(0, 14, 128);

        // Big 12h time + stacked AM/PM & seconds
        u8g2.setFont(u8g2_font_logisoso24_tn);
        u8g2.drawStr(4, 52, hm);
        u8g2.setFont(u8g2_font_7x14_tr);
        u8g2.drawStr(96, 36, ampm);
        u8g2.drawStr(96, 52, (String(":") + ss).c_str());
      } else {
        u8g2.setFont(u8g2_font_6x12_tr);
        u8g2.drawStr(16, 36, "Syncing NTP time...");
      }
      u8g2.sendBuffer();
    }
    return;
  }

  if (page == MODE_ACLOCK) {
    if (now >= nextClockDraw) {
      nextClockDraw = now + 250;
      struct tm tmNow;
      u8g2.clearBuffer();
      if (getLocalTime(&tmNow, 0)) {
        int cx = 64, cy = 32, r = 29;
        u8g2.drawCircle(cx, cy, r);
        for (int i = 0; i < 12; i++) {
          float a = i * 0.5236f;
          u8g2.drawLine(cx + (int)((r-3)*sinf(a)), cy - (int)((r-3)*cosf(a)),
                        cx + (int)(r*sinf(a)),     cy - (int)(r*cosf(a)));
        }
        float sa = tmNow.tm_sec * 0.10472f;
        float ma = (tmNow.tm_min + tmNow.tm_sec / 60.0f) * 0.10472f;
        float ha = ((tmNow.tm_hour % 12) + tmNow.tm_min / 60.0f) * 0.5236f;
        u8g2.drawLine(cx, cy, cx + (int)(15 * sinf(ha)), cy - (int)(15 * cosf(ha)));
        u8g2.drawLine(cx, cy, cx + (int)(22 * sinf(ma)), cy - (int)(22 * cosf(ma)));
        u8g2.drawLine(cx, cy, cx + (int)(25 * sinf(sa)), cy - (int)(25 * cosf(sa)));
        u8g2.drawDisc(cx, cy, 2);
      } else {
        u8g2.setFont(u8g2_font_6x12_tr);
        u8g2.drawStr(16, 36, "Syncing NTP time...");
      }
      u8g2.sendBuffer();
    }
    return;
  }

  if (page == MODE_WEATHER) {
    if (now >= nextClockDraw) {
      nextClockDraw = now + (raining && (now / 5000) % 2 == 0 ? 65 : 500);
      u8g2.clearBuffer();
      if (!wReady) {
        u8g2.setFont(u8g2_font_6x12_tr);
        u8g2.drawStr(14, 34, "Tap Weather button");
      } else if ((now / 5000) % 2 == 0) {
        // Page 1: Khulna current card (Raystar-style)
        if (raining) desk::rain(u8g2, now, 2, 4, 43, 45);
        else drawWeatherIcon(22, 24, wIcon, true);
        u8g2.setFont(u8g2_font_7x14_tr);
        u8g2.drawStr(50, 14, "Khulna");
        char b1[18], b2[18], b3[20];
        snprintf(b1, sizeof(b1), "Temp:  %dC", wTemp);
        snprintf(b2, sizeof(b2), "Feels: %dC", wFeels);
        snprintf(b3, sizeof(b3), "Hum: %d%%", wHum);
        u8g2.setFont(u8g2_font_6x12_tr);
        u8g2.drawStr(50, 29, b1);
        u8g2.drawStr(50, 42, b2);
        char age[16];
        unsigned long minutes = (now - weatherUpdated) / 60000;
        snprintf(age, sizeof(age), "%lum", minutes);
        u8g2.drawStr(2, 61, age);
        // Droplet icon + humidity
        u8g2.drawDisc(54, 54, 3);
        u8g2.drawTriangle(51, 53, 57, 53, 54, 48);
        u8g2.drawStr(62, 57, b3);
        u8g2.drawDisc(116, 58, 2); u8g2.drawCircle(123, 58, 2);
      } else {
        // Page 2: 3-day forecast (TUE WED THU style)
        for (int i = 0; i < 3; i++) {
          int cx = 21 + i * 43;
          u8g2.setFont(u8g2_font_6x12_tr);
          u8g2.drawStr(cx - u8g2.getStrWidth(wFc[i].day)/2, 11, wFc[i].day);
          drawWeatherIcon(cx, 26, wFc[i].ic, false);
          char tb[12];
          snprintf(tb, sizeof(tb), "%d/%d", wFc[i].lo, wFc[i].hi);
          u8g2.drawStr(cx - u8g2.getStrWidth(tb)/2, 49, tb);
        }
        u8g2.drawCircle(58, 59, 2); u8g2.drawDisc(69, 59, 2);
      }
      u8g2.sendBuffer();
    }
    return;
  }

  if (page == MODE_TEXT) {
    if (now >= nextTextDraw) {
      nextTextDraw = now + 25;
      u8g2.clearBuffer();
      if (bannerWidth) {
        u8g2.drawXBMP(scrollX, 0, bannerWidth, 64, bannerPixels);
        if (bannerScroll && (scrollX -= 2) < -bannerWidth) scrollX = 128;
      } else if (bannerScroll) {
        u8g2.setFont(u8g2_font_ncenB14_tr);
        int w = u8g2.getStrWidth(bannerText.c_str());
        u8g2.drawStr(scrollX, 40, bannerText.c_str());
        scrollX -= 2;
        if (scrollX < -w) scrollX = 128;
      } else {
        drawWrappedText(bannerText);
      }
      u8g2.sendBuffer();
    }
    return;
  }

  if (page == MODE_TIMER) {
    if (now >= nextTimerDraw) {
      nextTimerDraw = now + 100;
      long rem = timerPaused ? (long)pomoPausedRemaining : (long)(pomoEnd - now);
      u8g2.clearBuffer();
      if (rem <= 0) {
        unsigned long elapsed = now - pomoEnd;
        if (elapsed < 600) {
          int h = 2 + elapsed / 36;
          u8g2.drawRBox(34, 22 - h / 2, 20, h, min(4, h / 2));
          u8g2.drawRBox(74, 22 - h / 2, 20, h, min(4, h / 2));
        } else {
          int lift = (now / 230) % 2;
          drawHeart(44, 22 - lift, 9);
          drawHeart(84, 22 - lift, 9);
        }
        if (elapsed < 4500) {
          for (int i = 0; i < 4; i++)
            drawStar(12 + i * 33, 32 - (elapsed / 85 + i * 11) % 30, 2);
        }
        u8g2.setFont(u8g2_font_6x12_tr);
        u8g2.drawStr(28, 46, breakTimer ? "Break done!" : "Focus done!");
        u8g2.drawStr(8, 61, breakTimer ? "Next: 25m Focus" : "Next: 5m Break");
      } else {
        int sec = (rem + 999) / 1000;
        char buf[10];
        snprintf(buf, sizeof(buf), "%02d:%02d", sec / 60, sec % 60);
        u8g2.setFont(u8g2_font_logisoso24_tn);
        if (timerPaused) {
          u8g2.setFont(u8g2_font_6x12_tr);
          u8g2.drawStr(49, 12, "PAUSED");
        }
        u8g2.drawStr((128 - u8g2.getStrWidth(buf)) / 2, 38, buf);
        int eyeHeight = ((now / 180) % 24 == 0) ? 1 : 4;
        u8g2.drawRBox(52, 1, 8, eyeHeight, 1);
        u8g2.drawRBox(68, 1, 8, eyeHeight, 1);
        int barW = (int)((112LL * rem) / pomoTotal);
        u8g2.drawFrame(8, 50, 112, 8);
        u8g2.drawBox(8, 50, barW, 8);
      }
      u8g2.sendBuffer();
    }
    return;
  }

  if (page == MODE_STOPWATCH) {
    if (now >= nextTimerDraw) {
      nextTimerDraw = now + 50;
      unsigned long elapsed = stopwatchElapsed;
      if (stopwatchRunning) elapsed += now - stopwatchStarted;
      unsigned long tenths = elapsed / 100;
      char clock[16];
      snprintf(clock, sizeof(clock), "%02lu:%02lu:%02lu.%lu",
               tenths / 36000, (tenths / 600) % 60, (tenths / 10) % 60, tenths % 10);
      u8g2.clearBuffer();
      u8g2.setFont(u8g2_font_6x12_tr);
      u8g2.drawStr(38, 15, "STOPWATCH");
      u8g2.setFont(u8g2_font_7x14_tr);
      u8g2.drawStr((128 - u8g2.getStrWidth(clock)) / 2, 39, clock);
      u8g2.drawHLine(8, 48, 112);
      u8g2.drawStr(24, 62, stopwatchRunning ? "RUNNING" : "PAUSED");
      u8g2.sendBuffer();
    }
    return;
  }

  if (page == MODE_FX) {
    if (now >= nextFxDraw) {
      nextFxDraw = now + 35;
      u8g2.clearBuffer();
      if (fxType == 0) {
        u8g2.setFont(u8g2_font_6x12_tr);
        for (int i = 0; i < 16; i++) {
          char c[2] = { (char)random(33, 126), 0 };
          u8g2.drawStr(i * 8, matY[i], c);
          matY[i] = (matY[i] + random(3, 8)) % 72;
        }
      } else if (fxType == 1) {
        for (int i = 0; i < 24; i++) {
          starZ[i] -= 1;
          if (starZ[i] <= 0) { starX[i] = random(-64, 64); starY[i] = random(-32, 32); starZ[i] = 32; }
          int sx = 64 + (starX[i] * 16) / starZ[i], sy = 32 + (starY[i] * 16) / starZ[i];
          if (sx >= 0 && sx < 128 && sy >= 0 && sy < 64) u8g2.drawPixel(sx, sy);
        }
      } else if (fxType == 3) {
        drawCube(now);
      } else if (fxType == 4) {
        desk::train(u8g2, now);
      } else if (fxType == 5) {
        desk::rain(u8g2, now, 1, 1, 126, 62);
      } else if (fxType == 6) {
        desk::riverBoat(u8g2, now);
      } else if (fxType == 7) {
        desk::cableCar(u8g2, now);
      } else if (fxType == 8) {
        desk::nightCity(u8g2, now);
      } else if (fxType == 9) {
        desk::rocket(u8g2, now);
      } else if (fxType == 10) {
        desk::bicycle(u8g2, now);
      } else if (fxType == 11) {
        desk::lighthouse(u8g2, now);
      } else {
        u8g2.drawRFrame(dvdX, dvdY, 36, 18, 4);
        u8g2.setFont(u8g2_font_6x12_tr);
        u8g2.drawStr(dvdX + 9, dvdY + 13, "DVD");
        dvdX += dvdVx; dvdY += dvdVy;
        if (dvdX <= 0 || dvdX >= 92) dvdVx = -dvdVx;
        if (dvdY <= 0 || dvdY >= 46) dvdVy = -dvdVy;
      }
      u8g2.sendBuffer();
    }
    return;
  }

  if (page == MODE_SNAKE) {
    if (now >= nextSnk) {
      nextSnk = now + 130;
      const int8_t dx[] = {1, 0, -1, 0}, dy[] = {0, 1, 0, -1};
      snkDir = pendingDir;
      int8_t nx = (snkX[0] + dx[snkDir] + 32) % 32, ny = (snkY[0] + dy[snkDir] + 16) % 16;
      bool ate = nx == foodX && ny == foodY;
      bool grow = ate && snkLen < 64;
      if (snakeOccupies(nx, ny, grow ? snkLen : snkLen - 1)) {
        resetSnake();
      } else {
        if (grow) snkLen++;
        for (int i = snkLen - 1; i > 0; i--) { snkX[i] = snkX[i - 1]; snkY[i] = snkY[i - 1]; }
        snkX[0] = nx; snkY[0] = ny;
        if (ate) placeFood();
      }
      u8g2.clearBuffer();
      u8g2.drawBox(foodX * 4, foodY * 4, 4, 4);
      for (int i = 0; i < snkLen; i++) u8g2.drawRBox(snkX[i] * 4, snkY[i] * 4, 4, 4, 1);
      u8g2.sendBuffer();
    }
    return;
  }

  if (page == MODE_EQ) {
    if (now >= nextFxDraw) {
      nextFxDraw = now + 30;
      u8g2.clearBuffer();
      bool fresh = now - lastEq < 500;
      int bass = fresh ? (eqBars[0] + eqBars[1]) / 2 : 0;
      int eye = 2 + bass / 10;
      u8g2.drawRBox(51, 9 - eye / 2, 8, eye, 1);
      u8g2.drawRBox(69, 9 - eye / 2, 8, eye, 1);
      for (int i = 0; i < 16; i++) {
        int h = fresh ? eqBars[i] * 46 / 64 : 0;
        if (h >= eqPeak[i]) { eqPeak[i] = h; peakAt[i] = now; }
        else if (now - peakAt[i] > 280) eqPeak[i]--;
        if (h) u8g2.drawBox(i * 8 + 1, 64 - h, 6, h);
        u8g2.drawHLine(i * 8 + 1, 63 - eqPeak[i], 6);
      }
      u8g2.sendBuffer();
    }
    return;
  }

  if (page == MODE_SYS) {
    if (now >= nextFxDraw) {
      nextFxDraw = now + 250;
      char b1[20], b2[20];
      snprintf(b1, sizeof(b1), "CPU %3d%%", sysCpu);
      snprintf(b2, sizeof(b2), "RAM %3d%%", sysRam);
      u8g2.clearBuffer();
      u8g2.setFont(u8g2_font_6x12_tr);
      u8g2.drawStr(0, 11, b1);
      u8g2.drawFrame(54, 3, 72, 8);
      u8g2.drawBox(54, 3, (72 * sysCpu) / 100, 8);
      u8g2.drawStr(0, 25, b2);
      u8g2.drawFrame(54, 17, 72, 8);
      u8g2.drawBox(54, 17, (72 * sysRam) / 100, 8);
      u8g2.drawFrame(0, 31, 128, 33);
      for (int i = 0; i < 31; i++) {
        int y1 = 62 - (cpuHist[i] * 29) / 100;
        int y2 = 62 - (cpuHist[i + 1] * 29) / 100;
        u8g2.drawLine(i * 4 + 2, y1, (i + 1) * 4 + 2, y2);
      }
      u8g2.sendBuffer();
    }
    return;
  }

  if (page == MODE_PET) {
    if (now - petTick > 20000) {
      petTick = now;
      petHunger = max(0, petHunger - 1);
      petHappy = max(0, petHappy - (petSleep ? 0 : 1));
    }
    if (now >= nextFxDraw) {
      nextFxDraw = now + 120;
      u8g2.clearBuffer();
      int bounce = (!petSleep && (now / 350) % 2) ? -2 : 0;
      if (petSpecies == PET_CAT) {
        u8g2.drawTriangle(30, 20 + bounce, 34, 2 + bounce, 44, 13 + bounce);
        u8g2.drawTriangle(84, 13 + bounce, 94, 2 + bounce, 98, 20 + bounce);
      } else if (petSpecies == PET_RABBIT) {
        u8g2.drawRBox(35, 1 + bounce, 8, 18, 4);
        u8g2.drawRBox(85, 1 + bounce, 8, 18, 4);
        u8g2.setDrawColor(0);
        u8g2.drawVLine(39, 5 + bounce, 10);
        u8g2.drawVLine(89, 5 + bounce, 10);
        u8g2.setDrawColor(1);
      } else {
        u8g2.drawRBox(25, 12 + bounce, 9, 16, 4);
        u8g2.drawRBox(94, 12 + bounce, 9, 16, 4);
      }
      if (petSleep) {
        u8g2.drawBox(32, 22, 18, 3); u8g2.drawBox(78, 22, 18, 3);
        u8g2.setFont(u8g2_font_6x12_tr);
        u8g2.drawStr(98, 12 - ((now / 400) % 3) * 3, "z");
      } else if (now < petReactUntil) {
        drawHeart(40, 22 + bounce, 9);
        drawHeart(88, 22 + bounce, 9);
        u8g2.setFont(u8g2_font_6x12_tr);
        u8g2.drawStr(52, 46, petMsg);
      } else if (petHunger < 25 || petHappy < 25) {
        u8g2.drawRBox(30, 14, 20, 14, 3); u8g2.drawRBox(78, 14, 20, 14, 3);
        u8g2.drawFrame(54, 38, 20, 4);
      } else {
        u8g2.drawRBox(30, 10 + bounce, 20, 22, 5);
        u8g2.drawRBox(78, 10 + bounce, 20, 22, 5);
        u8g2.drawDisc(64, 36 + bounce, 4);
      }
      if (!petSleep && now >= petReactUntil && petHunger >= 25 && petHappy >= 25) {
        if (petSpecies == PET_DOG) {
          u8g2.drawRFrame(57, 37 + bounce, 14, 7, 3);
          u8g2.drawDisc(64, 39 + bounce, 2);
        } else if (petSpecies == PET_CAT) {
          u8g2.drawTriangle(61, 37 + bounce, 67, 37 + bounce, 64, 40 + bounce);
          u8g2.drawLine(64, 40 + bounce, 61, 42 + bounce);
          u8g2.drawLine(64, 40 + bounce, 67, 42 + bounce);
          for (int side : {-1, 1}) {
            u8g2.drawLine(58, 38 + bounce, 51 + side, 36 + bounce);
            u8g2.drawLine(70, 38 + bounce, 77 - side, 36 + bounce);
          }
        } else {
          u8g2.drawDisc(64, 39 + bounce, 2);
          u8g2.drawFrame(61, 41 + bounce, 3, 4);
          u8g2.drawFrame(64, 41 + bounce, 3, 4);
        }
      }
      u8g2.setFont(u8g2_font_6x12_tr);
      u8g2.drawStr(0, 62, "F"); u8g2.drawFrame(8, 54, 50, 7); u8g2.drawBox(8, 54, petHunger / 2, 7);
      u8g2.drawStr(66, 62, "H"); u8g2.drawFrame(74, 54, 50, 7); u8g2.drawBox(74, 54, petHappy / 2, 7);
      u8g2.sendBuffer();
    }
    return;
  }

  if (page == MODE_DINO) {
    if (now >= nextDino) {
      nextDino = now + 35;
      dinoY += dinoVy;
      dinoVy -= 0.75f;
      if (dinoY <= 0) { dinoY = 0; dinoVy = 0; }
      cactX -= (4 + min(4, dinoScore / 15));
      if (cactX < -8) { cactX = 128 + random(0, 30); dinoScore++; if (dinoScore > dinoBest) dinoBest = dinoScore; }
      // Collision check (dino at x=16..26, ground y=54)
      if (cactX < 25 && cactX + 6 > 16 && dinoY < 11) {
        dinoScore = 0; cactX = 135;
      }
      u8g2.clearBuffer();
      u8g2.drawHLine(0, 55, 128);
      int dy = 55 - 12 - (int)dinoY;
      u8g2.drawRBox(16, dy, 10, 12, 2);
      u8g2.drawBox(cactX, 44, 6, 11);
      char sb[24];
      snprintf(sb, sizeof(sb), "S:%d  HI:%d", dinoScore, dinoBest);
      u8g2.setFont(u8g2_font_6x12_tr);
      u8g2.drawStr(2, 11, sb);
      u8g2.sendBuffer();
    }
    return;
  }

  if (page == MODE_HUD) {
    if (now >= nextClockDraw) {
      nextClockDraw = now + 250;
      u8g2.clearBuffer();
      // Cyberpunk corner brackets
      u8g2.drawHLine(0, 0, 8); u8g2.drawVLine(0, 0, 8);
      u8g2.drawHLine(120, 0, 8); u8g2.drawVLine(127, 0, 8);
      u8g2.drawHLine(0, 63, 8); u8g2.drawVLine(0, 56, 8);
      u8g2.drawHLine(120, 63, 8); u8g2.drawVLine(127, 56, 8);

      // Top bar: Khulna temp + WiFi signal bars
      u8g2.setFont(u8g2_font_6x12_tr);
      char topL[20];
      if (wReady) snprintf(topL, sizeof(topL), "KHL %dC %d%%", wTemp, wHum);
      else snprintf(topL, sizeof(topL), "ESP32-S3 HUD");
      u8g2.drawStr(6, 11, topL);
      int bars = constrain((WiFi.RSSI() + 100) / 14, 1, 4);
      for (int i = 0; i < 4; i++) {
        int bh = (i + 1) * 2;
        if (i < bars) u8g2.drawBox(104 + i * 5, 11 - bh, 3, bh);
        else u8g2.drawFrame(104 + i * 5, 11 - bh, 3, bh);
      }

      // Center big 12h clock
      struct tm tmNow;
      if (getLocalTime(&tmNow, 0)) {
        char hm[8], ss[6], ampm[4];
        strftime(hm, sizeof(hm), "%I:%M", &tmNow);
        strftime(ss, sizeof(ss), ":%S", &tmNow);
        strftime(ampm, sizeof(ampm), "%p", &tmNow);
        u8g2.setFont(u8g2_font_logisoso24_tn);
        u8g2.drawStr(6, 43, hm);
        u8g2.setFont(u8g2_font_6x12_tr);
        u8g2.drawStr(96, 30, ampm);
        u8g2.setFont(u8g2_font_7x14_tr);
        u8g2.drawStr(96, 44, ss);
      } else {
        u8g2.drawStr(24, 36, "Syncing NTP...");
      }

      // Bottom strip: CPU & RAM bars
      char bot[26];
      snprintf(bot, sizeof(bot), "CPU:%2d%%  RAM:%2d%%", sysCpu, sysRam);
      u8g2.setFont(u8g2_font_6x12_tr);
      u8g2.drawStr(14, 59, bot);
      u8g2.sendBuffer();
    }
    return;
  }

  if (page == MODE_MEDIA) {
    if (now >= nextFxDraw) {
      nextFxDraw = now + 70;
      u8g2.clearBuffer();
      // Animated music bars icon on left
      for (int i = 0; i < 3; i++) {
        int h = 4 + ((now / 90 + i * 3) % 10);
        u8g2.drawBox(4 + i * 4, 18 - h, 3, h);
      }
      u8g2.setFont(u8g2_font_6x12_tr);
      u8g2.drawStr(20, 14, "NOW PLAYING");
      u8g2.drawHLine(0, 20, 128);

      if (mediaWidth) {
        u8g2.drawXBMP(-npScrollX, 20, mediaWidth, MEDIA_HEIGHT, mediaPixels);
        if (mediaWidth > 128) npScrollX = (npScrollX + 2) % (mediaWidth + 16);
      } else {
        u8g2.setFont(u8g2_font_7x14_tr);
        int tw = u8g2.getStrWidth(npTitle.c_str());
        if (tw > 124) {
          u8g2.drawStr(2 - npScrollX, 37, npTitle.c_str());
          npScrollX = (npScrollX + 2) % (tw + 30);
        } else {
          u8g2.drawStr(2, 37, npTitle.c_str());
        }
        u8g2.setFont(u8g2_font_6x12_tr);
        u8g2.drawStr(2, 51, npSub.substring(0, 21).c_str());
      }
      u8g2.sendBuffer();
    }
    return;
  }

  if (page == MODE_CRYPTO) {
    if (now >= nextClockDraw) {
      nextClockDraw = now + 500;
      u8g2.clearBuffer();
      u8g2.setFont(u8g2_font_6x12_tr);
      if (!crReady) {
        u8g2.drawStr(10, 34, "Tap Crypto/USD button");
      } else {
        u8g2.drawStr(2, 11, ("BTC $" + crBtc).c_str());
        u8g2.drawStr(88, 11, crChg.c_str());
        u8g2.drawStr(2, 24, ("1 USD = " + crUsd + " BDT").c_str());
        u8g2.drawFrame(0, 29, 128, 35);
        for (int i = 0; i < 23; i++) {
          u8g2.drawLine(4 + i * 5, 60 - crSpark[i], 4 + (i + 1) * 5, 60 - crSpark[i + 1]);
        }
      }
      u8g2.sendBuffer();
    }
    return;
  }

  if (page == MODE_PONG) {
    if (now >= nextPong) {
      nextPong = now + 25;
      pongBx += pongVx; pongBy += pongVy;
      if (pongBy <= 10 || pongBy >= 61) pongVy = -pongVy;
      // Simple AI tracks ball with speed limit
      int target = (int)pongBy - 9;
      if (pongP2 < target) pongP2 = min(46, pongP2 + 2);
      else if (pongP2 > target) pongP2 = max(10, pongP2 - 2);

      // Paddle collisions
      if (pongBx <= 8 && pongBx >= 4 && pongBy >= pongP1 && pongBy <= pongP1 + 18) pongVx = fabs(pongVx);
      if (pongBx >= 119 && pongBx <= 123 && pongBy >= pongP2 && pongBy <= pongP2 + 18) pongVx = -fabs(pongVx);
      if (pongBx < 0) { pongS2++; pongBx = 64; pongBy = 32; pongVx = 2.4f; }
      if (pongBx > 128) { pongS1++; pongBx = 64; pongBy = 32; pongVx = -2.4f; }

      u8g2.clearBuffer();
      u8g2.setFont(u8g2_font_6x12_tr);
      char sc[16]; snprintf(sc, sizeof(sc), "YOU %d : %d AI", pongS1, pongS2);
      u8g2.drawStr((128 - u8g2.getStrWidth(sc)) / 2, 9, sc);
      u8g2.drawHLine(0, 10, 128);
      for (int y = 12; y < 64; y += 6) u8g2.drawVLine(64, y, 3);
      u8g2.drawBox(4, pongP1, 3, 18);
      u8g2.drawBox(121, pongP2, 3, 18);
      u8g2.drawDisc((int)pongBx, (int)pongBy, 2);
      u8g2.sendBuffer();
    }
    return;
  }

  if (!blinking && now >= nextBlink) {
    blinking = true;
    tgtH = 2;
    nextBlink = now + random(2200, 5000);
  } else if (blinking && curH < 4.5f) {
    blinking = false;
    tgtH = (mood == SURPRISED) ? 42 : (mood == SUSPICIOUS ? 14 : 34);
  }

  if ((int32_t)(now - nextMove) >= 0) {
    tgtX = random(-14, 15);
    tgtY = random(-8, 9);
    nextMove = now + random(800, 2600);
  }

  if (autoMood && now >= nextMood) {
    setMood((Mood)((mood + 1) % MOOD_COUNT));
    nextMood = now + 4000;
  }

  static unsigned long lastEye = 0;
  static float vx = 0, vy = 0;
  float dt = min(80UL, now - lastEye) * 0.001f;
  lastEye = now;
  springGaze(curX, vx, tgtX, dt);
  springGaze(curY, vy, tgtY, dt);
  curW = lerpF(curW, tgtW, 1 - expf(-10 * dt));
  float speed = blinking ? 36 : (mood == SLEEPY ? 7 : 18);
  curH = lerpF(curH, tgtH, 1 - expf(-speed * dt));

  drawEyes(curX, curY, curW, curH, mood);
  delay(1);
}
