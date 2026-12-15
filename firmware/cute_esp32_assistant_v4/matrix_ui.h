#pragma once
/*
  ===========================================================
   matrix_ui.h  -  Full-screen 128x64 canvas, controlled from the web
  ===========================================================
   The CANVAS page uses the WHOLE 128x64 OLED (no 8x8 grid, no side
   text). You control it from any phone or PC browser:

     * Draw     pen, eraser, line, rect, circle, flood fill, shifts,
                flips, invert, presets, image import (dithered),
                4 save slots kept in flash
     * Text     scrolling (or static) text, size 1-6, adjustable speed
     * Animate  Heartbeat, Rain, Scanner, Game of Life, Ripple, Spiral,
                Starfield - all at full 128x64 resolution
     * Brightness slider (controls the whole OLED)

   The browser shows a live copy of the OLED. The preview can be
   switched between plain pixels and an "LED matrix" dot look - the
   matrix style now only exists in the web page.

   On the device: the CANVAS page is part of the page cycle (short
   press). Touch on that page cycles
   Draw -> Text -> each animation -> Draw.

   How it works: one 128x64 1-bit GFXcanvas1 ("frameCv") holds the
   picture. Draw mode copies what the browser sends into it; Text and
   Animate render into it with normal Adafruit_GFX calls. The OLED
   page and the browser preview both just show that canvas.

   This file is included by the main sketch (see the include line
   right before the "GRAPHICS PRIMITIVES" section). It uses things
   the main sketch already provides: display, changePage(),
   registerActivity(), finishRender(), reached(), elapsed(),
   displayDimmed, MATRIX_PAGE, SCREEN_WIDTH, SCREEN_HEIGHT.
  ===========================================================
*/

#include <WebServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <DNSServer.h>
#include <Update.h>
#include <ctype.h>

// =====================================================
// TYPES AND STATE
// =====================================================

#define FB_W SCREEN_WIDTH
#define FB_H SCREEN_HEIGHT
#define FB_ROW_BYTES (FB_W / 8)
#define FB_BYTES (FB_ROW_BYTES * FB_H)      // 1024 bytes, 1 bit per pixel

enum MatrixMode { MX_DRAW, MX_TEXT, MX_ANIM };

enum MatrixAnim {
  ANIM_HEARTBEAT, ANIM_RAIN, ANIM_SCANNER, ANIM_LIFE, ANIM_RIPPLE, ANIM_SPIRAL,
  ANIM_STARS,
  ANIM_COUNT
};

// Default step time (ms) for each animation
const uint16_t animDefaultMs[] = { 45, 40, 25, 120, 50, 40, 35 };

static_assert(sizeof(animDefaultMs) / sizeof(animDefaultMs[0]) == (size_t)ANIM_COUNT,
              "animDefaultMs[] must match MatrixAnim");

#define MATRIX_TEXT_MAX 63
#define MATRIX_SLOTS 4          // 4 x 1 KB in flash (NVS is small, keep it modest)

#define TEXT_SPEED_MIN 15
#define TEXT_SPEED_MAX 200
#define ANIM_SPEED_MIN 20
#define ANIM_SPEED_MAX 400
#define TEXT_SIZE_MIN 1
#define TEXT_SIZE_MAX 6
#define TEXT_STEP_PX 2          // pixels the text moves per scroll step

// The picture. GFXcanvas1 keeps it row by row, 16 bytes per row, and
// bit 7 of each byte is the LEFT-most pixel (same as the web page uses).
GFXcanvas1 frameCv(FB_W, FB_H);
uint8_t* frameBuf = nullptr;
bool matrixReady = false;

uint32_t frameVersion = 1;       // bumped whenever the picture changes
uint32_t slotVersion = 1;        // bumped whenever a slot is saved

MatrixMode matrixMode = MX_DRAW;
uint8_t currentAnim = 0;

uint16_t textSpeedMs = 40;       // ms per scroll step
uint16_t animSpeedMs = 45;       // ms per animation step
uint8_t textSizeSetting = 3;     // 1..6
bool textAlwaysScroll = true;    // false = short text is shown centred and still
char matrixText[MATRIX_TEXT_MAX + 1] = "HELLO!";

uint8_t mxSlots[MATRIX_SLOTS][FB_BYTES];

bool matrixDirty = true;         // OLED needs a redraw
unsigned long nextMatrixStep = 0;

// Last time a *visible* browser tab polled /api/state. Keeps the canvas
// engine running for a web preview even when the OLED is on another page,
// while letting it stop once nobody is watching.
unsigned long webVisibleAt = 0;

uint8_t userContrast = 0xCF;     // OLED brightness (0..255)

bool settingsDirty = false;
unsigned long settingsDirtyAt = 0;

WebServer server(80);
Preferences prefs;
bool webStarted = false;

// Captive-portal DNS for the setup AP (answers every name with the AP IP)
DNSServer dnsServer;
bool dnsStarted = false;

// ----- text scrolling -----
int textScrollPos = 0;           // pixels scrolled so far
bool textNeedsRedraw = true;

// ----- animation state -----
uint32_t animStep = 0;

#define RAIN_DROPS 36
int16_t rainX[RAIN_DROPS], rainY[RAIN_DROPS];
uint8_t rainSpd[RAIN_DROPS], rainLen[RAIN_DROPS];

int16_t scanX = 8;
int8_t scanDir = 1;

#define LIFE_CELL 2                              // each cell is 2x2 pixels
#define LIFE_W (FB_W / LIFE_CELL)                // 64 (must be a power of two)
#define LIFE_H (FB_H / LIFE_CELL)                // 32 (must be a power of two)
#define LIFE_ROW_BYTES (LIFE_W / 8)
#define LIFE_BYTES (LIFE_ROW_BYTES * LIFE_H)
uint8_t lifeCur[LIFE_BYTES], lifeNext[LIFE_BYTES], lifePrev[LIFE_BYTES];

#define STAR_COUNT 48
float starX[STAR_COUNT], starY[STAR_COUNT], starZ[STAR_COUNT];

// =====================================================
// SMALL HELPERS
// =====================================================

static inline void frameChanged() {
  frameVersion++;
  matrixDirty = true;
}

// Strict hex -> bytes. Checks every character BEFORE writing anything.
bool hexToBytes(const char* s, size_t len, uint8_t* out, size_t outLen) {
  if (len != outLen * 2) return false;

  for (size_t i = 0; i < len; i++) {
    if (!isxdigit((unsigned char)s[i])) return false;
  }

  for (size_t i = 0; i < outLen; i++) {
    char b[3] = { s[i * 2], s[i * 2 + 1], '\0' };
    out[i] = (uint8_t)strtoul(b, nullptr, 16);
  }

  return true;
}

void jsonEscape(const char* in, char* out, size_t outLen) {
  size_t j = 0;

  for (size_t i = 0; in[i] != '\0' && j + 2 < outLen; i++) {
    char c = in[i];

    if (c == '"' || c == '\\') out[j++] = '\\';
    out[j++] = c;
  }

  out[j] = '\0';
}

static inline int brightnessPercent() {
  return (userContrast * 100 + 127) / 255;
}

void markSettingsDirty() {
  settingsDirty = true;
  settingsDirtyAt = millis();
}

// While the screen is dimmed for power saving, the power-saving code
// owns the contrast; registerActivity() restores userContrast on wake.
void applyContrast() {
  if (displayDimmed) return;

  display.ssd1306_command(SSD1306_SETCONTRAST);
  display.ssd1306_command(userContrast);
}

bool frameIsBlank() {
  for (int i = 0; i < FB_BYTES; i++) {
    if (frameBuf[i]) return false;
  }
  return true;
}

// =====================================================
// DRAWING HELPERS (all draw into frameCv)
// =====================================================

// Filled heart from the classic implicit curve (x^2+y^2-1)^3 - x^2*y^3 <= 0.
// s = pixels per unit (s = 22 gives a heart about 53 px wide and 50 px tall).
void cvHeart(int cx, int cy, float s) {
  int xr = (int)(1.3f * s) + 1;
  int yUp = (int)(1.3f * s) + 1;
  int yDn = (int)(1.05f * s) + 1;

  for (int py = -yUp; py <= yDn; py++) {
    float v = -py / s;

    for (int px = -xr; px <= xr; px++) {
      float u = px / s;
      float a = u * u + v * v - 1.0f;

      if (a * a * a - u * u * v * v * v <= 0.0f) {
        frameCv.drawPixel(cx + px, cy + py, 1);
      }
    }
  }
}

// Factory pictures for the save slots (used until you save your own)
void drawPresetToFrame(int i) {
  frameCv.fillScreen(0);
  frameCv.setTextColor(1);
  frameCv.setTextWrap(false);

  switch (i) {
    case 0:   // heart
      cvHeart(64, 34, 22.0f);
      break;

    case 1: { // smiley
      frameCv.drawCircle(64, 32, 29, 1);
      frameCv.drawCircle(64, 32, 28, 1);
      frameCv.fillCircle(52, 24, 4, 1);
      frameCv.fillCircle(76, 24, 4, 1);

      for (int k = 0; k <= 40; k++) {
        float a = 0.35f + k * (3.14159265f - 0.7f) / 40.0f;
        frameCv.fillRect((int)(64 + 16 * cosf(a)), (int)(36 + 16 * sinf(a)), 2, 2, 1);
      }
      break;
    }

    case 2:   // framed label
      frameCv.drawRect(0, 0, FB_W, FB_H, 1);
      frameCv.drawRect(3, 3, FB_W - 6, FB_H - 6, 1);
      frameCv.setTextSize(3);
      frameCv.setCursor(20, 20);
      frameCv.print("ESP32");
      break;

    default:  // checkerboard of 4x4 squares
      for (int y = 0; y < FB_H; y++) {
        for (int x = 0; x < FB_W; x++) {
          if (((x >> 2) + (y >> 2)) & 1) frameCv.drawPixel(x, y, 1);
        }
      }
      break;
  }
}

// =====================================================
// PERSISTENCE (flash, via Preferences)
// =====================================================

void matrixLoadSettings() {
  prefs.begin("matrix", false);

  for (int i = 0; i < MATRIX_SLOTS; i++) {
    char key[4];
    snprintf(key, sizeof(key), "f%d", i);

    if (prefs.getBytesLength(key) == FB_BYTES) {
      prefs.getBytes(key, mxSlots[i], FB_BYTES);
    } else {
      drawPresetToFrame(i);                        // nothing saved yet: factory picture
      memcpy(mxSlots[i], frameBuf, FB_BYTES);
    }
  }

  userContrast = prefs.getUChar("contrast", 0xCF);
  textSpeedMs = constrain((int)prefs.getUShort("tspd", 40), TEXT_SPEED_MIN, TEXT_SPEED_MAX);
  animSpeedMs = constrain((int)prefs.getUShort("aspd", 45), ANIM_SPEED_MIN, ANIM_SPEED_MAX);
  textSizeSetting = constrain((int)prefs.getUChar("tsize", 3), TEXT_SIZE_MIN, TEXT_SIZE_MAX);
  textAlwaysScroll = prefs.getBool("tscr", true);

  String t = prefs.getString("text", "HELLO!");
  strlcpy(matrixText, t.c_str(), sizeof(matrixText));

  prefs.end();
}

void matrixSaveSettings() {
  prefs.begin("matrix", false);

  prefs.putUChar("contrast", userContrast);
  prefs.putUShort("tspd", textSpeedMs);
  prefs.putUShort("aspd", animSpeedMs);
  prefs.putUChar("tsize", textSizeSetting);
  prefs.putBool("tscr", textAlwaysScroll);
  prefs.putString("text", matrixText);

  prefs.end();
  settingsDirty = false;
}

// Returns false when flash refused the write (for example: full)
bool matrixSaveSlot(int i) {
  char key[4];
  snprintf(key, sizeof(key), "f%d", i);

  prefs.begin("matrix", false);
  size_t written = prefs.putBytes(key, mxSlots[i], FB_BYTES);
  prefs.end();

  return written == FB_BYTES;
}

// =====================================================
// TEXT MODE
// =====================================================

// Keep printable ASCII only (the built-in font has nothing else)
void setMatrixText(const String& s) {
  int j = 0;

  for (unsigned int i = 0; i < s.length() && j < MATRIX_TEXT_MAX; i++) {
    char c = s[i];
    if (c >= 32 && c <= 126) matrixText[j++] = c;
  }

  matrixText[j] = '\0';

  if (j == 0) strlcpy(matrixText, " ", sizeof(matrixText));

  textScrollPos = 0;
  textNeedsRedraw = true;
  markSettingsDirty();
}

static inline int textPixelWidth() {
  // 6 px per character at size 1, the last column of the last letter is blank
  return (int)strlen(matrixText) * 6 * textSizeSetting - textSizeSetting;
}

static inline bool textIsScrolling() {
  return textAlwaysScroll || textPixelWidth() > FB_W;
}

// Returns true when the picture changed and the OLED needs a refresh
bool stepText() {
  bool scrolling = textIsScrolling();

  if (!scrolling && !textNeedsRedraw) return false;   // still text: draw it once

  int w = textPixelWidth();
  int y = (FB_H - 8 * textSizeSetting) / 2;
  int x = scrolling ? (FB_W - textScrollPos) : (FB_W - w) / 2;

  frameCv.fillScreen(0);
  frameCv.setTextWrap(false);
  frameCv.setTextSize(textSizeSetting);
  frameCv.setTextColor(1);
  frameCv.setCursor(x, y);
  frameCv.print(matrixText);

  textNeedsRedraw = false;

  if (scrolling) {
    textScrollPos += TEXT_STEP_PX;
    if (textScrollPos > FB_W + w) textScrollPos = 0;   // fully left the screen: restart
  }

  return true;
}

// =====================================================
// ANIMATIONS (full 128x64)
// =====================================================

// --- Heartbeat: lub-dub, the heart grows and shrinks ---
void stepHeartbeat() {
  static const uint8_t beat[24] = {
    20, 22, 25, 27, 25, 22, 20, 21, 24, 26, 24, 21,
    20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20
  };

  frameCv.fillScreen(0);
  cvHeart(64, 34, (float)beat[animStep % 24] - 0.5f);
  animStep++;
}

// --- Rain ---
void rainReset(int i, bool anywhere) {
  rainX[i] = random(FB_W);
  rainSpd[i] = random(3, 8);
  rainLen[i] = random(3, 9);
  rainY[i] = anywhere ? (int16_t)random(-FB_H, FB_H) : (int16_t)(-random(0, 24));
}

void stepRain() {
  frameCv.fillScreen(0);

  for (int i = 0; i < RAIN_DROPS; i++) {
    rainY[i] += rainSpd[i];

    if (rainY[i] - rainLen[i] > FB_H) {
      rainReset(i, false);
      continue;
    }

    frameCv.drawFastVLine(rainX[i], rainY[i] - rainLen[i], rainLen[i], 1);

    if (rainY[i] >= FB_H - 3) {                  // little splash on the ground
      frameCv.drawPixel(rainX[i] - 2, FB_H - 1, 1);
      frameCv.drawPixel(rainX[i] + 2, FB_H - 1, 1);
    }
  }
}

// --- Scanner: a bar sweeping left and right with a fading trail ---
void stepScanner() {
  frameCv.fillScreen(0);

  for (int k = 1; k <= 5; k++) {                 // trail: further away = more faded
    int tx = scanX - scanDir * k * 5;

    for (int y = 0; y < FB_H; y += (k + 1)) {
      frameCv.drawFastHLine(tx - 1, y, 3, 1);
    }
  }

  frameCv.fillRect(scanX - 3, 0, 7, FB_H, 1);    // the bar

  scanX += scanDir * 4;

  if (scanX >= FB_W - 4) { scanX = FB_W - 4; scanDir = -1; }
  else if (scanX <= 3)   { scanX = 3;        scanDir = 1;  }
}

// --- Conway's Game of Life: 64x32 cells of 2x2 pixels, wraps around the edges ---
static inline bool lifeGet(const uint8_t* b, int x, int y) {
  x &= (LIFE_W - 1);                             // also wraps negative numbers
  y &= (LIFE_H - 1);
  return (b[y * LIFE_ROW_BYTES + (x >> 3)] & (0x80 >> (x & 7))) != 0;
}

void lifeDraw() {
  frameCv.fillScreen(0);

  for (int y = 0; y < LIFE_H; y++) {
    for (int x = 0; x < LIFE_W; x++) {
      if (lifeGet(lifeCur, x, y)) {
        frameCv.fillRect(x * LIFE_CELL, y * LIFE_CELL, LIFE_CELL, LIFE_CELL, 1);
      }
    }
  }
}

void seedLife() {
  for (int i = 0; i < LIFE_BYTES; i++) {
    lifeCur[i] = (uint8_t)(esp_random() & esp_random());   // about 25 % alive
  }

  memset(lifePrev, 0, sizeof(lifePrev));
  animStep = 0;
  lifeDraw();
}

void stepLife() {
  memset(lifeNext, 0, sizeof(lifeNext));

  for (int y = 0; y < LIFE_H; y++) {
    for (int x = 0; x < LIFE_W; x++) {
      int n = 0;

      for (int dy = -1; dy <= 1; dy++) {
        for (int dx = -1; dx <= 1; dx++) {
          if (dx == 0 && dy == 0) continue;
          if (lifeGet(lifeCur, x + dx, y + dy)) n++;
        }
      }

      bool alive = lifeGet(lifeCur, x, y);

      if ((alive && (n == 2 || n == 3)) || (!alive && n == 3)) {
        lifeNext[y * LIFE_ROW_BYTES + (x >> 3)] |= (uint8_t)(0x80 >> (x & 7));
      }
    }
  }

  bool empty = true;
  for (int i = 0; i < LIFE_BYTES; i++) {
    if (lifeNext[i]) { empty = false; break; }
  }

  bool stuck = memcmp(lifeNext, lifeCur, LIFE_BYTES) == 0 ||    // nothing changes any more
               memcmp(lifeNext, lifePrev, LIFE_BYTES) == 0;     // blinking back and forth

  animStep++;

  if (empty || stuck || animStep > 400) {
    seedLife();                                  // start a new colony
    return;
  }

  memcpy(lifePrev, lifeCur, LIFE_BYTES);
  memcpy(lifeCur, lifeNext, LIFE_BYTES);
  lifeDraw();
}

// --- Ripple: rings expanding from the centre ---
void stepRipple() {
  frameCv.fillScreen(0);
  frameCv.fillCircle(64, 32, 2, 1);

  for (int k = 0; k < 4; k++) {
    int r = (int)((animStep * 2 + k * 20) % 80);

    if (r > 0) {
      frameCv.drawCircle(64, 32, r, 1);
      if (r < 40) frameCv.drawCircle(64, 32, r + 1, 1);   // thicker while still small
    }
  }

  animStep++;
}

// --- Spiral: a spinning three-armed galaxy ---
void stepSpiral() {
  frameCv.fillScreen(0);

  float phase = animStep * 0.12f;

  for (int arm = 0; arm < 3; arm++) {
    for (int i = 1; i <= 70; i++) {
      float a = i * 0.2f + phase + arm * 2.0943951f;
      float r = i * 0.9f;

      int x = (int)(64 + r * cosf(a));
      int y = (int)(32 + r * 0.5f * sinf(a));

      if (i > 20) frameCv.fillRect(x, y, 2, 2, 1);
      else        frameCv.drawPixel(x, y, 1);
    }
  }

  animStep++;
}

// --- Starfield: flying through space ---
void starReset(int i, bool anywhere) {
  starX[i] = random(-1000, 1001) / 1000.0f;
  starY[i] = random(-1000, 1001) / 1000.0f;
  starZ[i] = anywhere ? random(100, 1001) / 1000.0f : 1.0f;
}

void stepStars() {
  frameCv.fillScreen(0);

  for (int i = 0; i < STAR_COUNT; i++) {
    starZ[i] -= 0.025f;

    if (starZ[i] <= 0.04f) {
      starReset(i, false);
      continue;
    }

    float k = 1.0f / starZ[i];
    int sx = 64 + (int)(starX[i] * k * 34.0f);
    int sy = 32 + (int)(starY[i] * k * 20.0f);

    if (sx < 0 || sx >= FB_W || sy < 0 || sy >= FB_H) {
      starReset(i, false);
      continue;
    }

    if (starZ[i] < 0.25f) {                      // close stars leave a streak
      float kp = 1.0f / (starZ[i] + 0.05f);
      int px = 64 + (int)(starX[i] * kp * 34.0f);
      int py = 32 + (int)(starY[i] * kp * 20.0f);
      frameCv.drawLine(px, py, sx, sy, 1);
    }

    if (starZ[i] < 0.5f) frameCv.fillRect(sx, sy, 2, 2, 1);
    else frameCv.drawPixel(sx, sy, 1);
  }
}

void initAnimation(uint8_t id) {
  animStep = 0;
  frameCv.fillScreen(0);

  switch (id) {
    case ANIM_RAIN:
      for (int i = 0; i < RAIN_DROPS; i++) rainReset(i, true);
      break;

    case ANIM_SCANNER:
      scanX = 8;
      scanDir = 1;
      break;

    case ANIM_LIFE:
      seedLife();
      break;

    case ANIM_STARS:
      for (int i = 0; i < STAR_COUNT; i++) starReset(i, true);
      break;

    default:
      break;
  }

  frameChanged();
}

void stepAnimation() {
  switch (currentAnim) {
    case ANIM_HEARTBEAT: stepHeartbeat(); break;
    case ANIM_RAIN:      stepRain();      break;
    case ANIM_SCANNER:   stepScanner();   break;
    case ANIM_LIFE:      stepLife();      break;
    case ANIM_RIPPLE:    stepRipple();    break;
    case ANIM_SPIRAL:    stepSpiral();    break;
    case ANIM_STARS:     stepStars();     break;
    default: break;
  }
}

// =====================================================
// MODE CONTROL
// =====================================================

void setMatrixMode(MatrixMode m) {
  matrixMode = m;

  if (m == MX_TEXT) {
    textScrollPos = 0;
    textNeedsRedraw = true;
  } else if (m == MX_ANIM) {
    initAnimation(currentAnim);
  }

  nextMatrixStep = millis();   // run the first step immediately
  frameChanged();
}

// Touch on the CANVAS page: Draw -> Text -> animations -> Draw
void matrixCycleNext() {
  if (!matrixReady) return;

  if (matrixMode == MX_DRAW) {
    setMatrixMode(MX_TEXT);
  } else if (matrixMode == MX_TEXT) {
    currentAnim = 0;
    animSpeedMs = animDefaultMs[0];
    setMatrixMode(MX_ANIM);
  } else if (currentAnim + 1 < ANIM_COUNT) {
    currentAnim++;
    animSpeedMs = animDefaultMs[currentAnim];
    setMatrixMode(MX_ANIM);
  } else {
    setMatrixMode(MX_DRAW);   // keep the last frame so you can edit it
  }
}

// Runs every loop; cheap when nothing is due
void updateMatrixEngine(unsigned long now) {
  if (matrixMode == MX_DRAW) return;

  // Only animate while the canvas is actually being watched: either the OLED
  // is showing CANVAS, or a browser tab that is on screen is previewing it.
  // Otherwise this is invisible work burning CPU and battery.
  bool watched = (currentPage == MATRIX_PAGE) ||
                 (webVisibleAt && elapsed(now, webVisibleAt) < 4000UL);

  if (!watched) return;
  if (!reached(now, nextMatrixStep)) return;

  nextMatrixStep = now + (matrixMode == MX_TEXT ? textSpeedMs : animSpeedMs);

  if (matrixMode == MX_TEXT) {
    if (stepText()) frameChanged();
  } else {
    stepAnimation();
    frameChanged();
  }
}

// =====================================================
// OLED RENDERING (the whole 128x64 screen is the picture)
// =====================================================

void drawMatrixPage() {
  matrixDirty = false;

  display.clearDisplay();

  if (!matrixReady) {                      // canvas memory could not be allocated
    drawCenteredText("CANVAS OFF", 28);
    finishRender();
    return;
  }

  display.drawBitmap(0, 0, frameBuf, FB_W, FB_H, SSD1306_WHITE);

  // Nothing drawn yet: tell the user where to go
  if (matrixMode == MX_DRAW && frameIsBlank()) {
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);

    display.setCursor(10, 14);
    display.print("Open in browser:");

    display.setCursor(10, 28);
    display.print("esp32-matrix.local");

    display.setCursor(10, 42);

    if (WiFi.status() == WL_CONNECTED) display.print(WiFi.localIP());
    else display.print("(Wi-Fi not connected)");
  }

  finishRender();
}

// =====================================================
// WEB PAGE (served from flash)
// =====================================================

const char INDEX_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="en"><head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>ESP32 OLED Studio</title>
<style>
:root{--bg:#0e1116;--card:#171b22;--line:#2a3140;--txt:#e6edf3;--mut:#8b96a5;--on:#3aa0ff}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
[hidden]{display:none!important}
body{margin:0;font-family:system-ui,"Segoe UI",Roboto,sans-serif;background:var(--bg);color:var(--txt);display:flex;justify-content:center}
.wrap{width:100%;max-width:680px;padding:14px}
h1{font-size:18px;margin:4px 0 12px;display:flex;justify-content:space-between;align-items:center}
#status{font-size:12px;color:var(--mut);font-weight:400}
.card{background:var(--card);border:1px solid var(--line);border-radius:14px;padding:12px;margin-bottom:12px}
.lbl{font-size:12px;color:var(--mut);margin:2px 0 8px}
.row{display:flex;gap:6px;flex-wrap:wrap;margin-bottom:8px;align-items:center}
.tabs{display:flex;gap:6px;margin-bottom:12px}
.tabs button{flex:1}
button{background:#222a36;color:var(--txt);border:1px solid var(--line);border-radius:10px;padding:9px 10px;font-size:14px;cursor:pointer}
button:active{transform:scale(.97)}
button.active{background:var(--on);color:#04121f;border-color:var(--on);font-weight:600}
.screen{display:block;width:100%;height:auto;background:#04070b;border-radius:8px;border:1px solid var(--line);touch-action:none;user-select:none;-webkit-user-select:none;cursor:crosshair}
.screen.ro{cursor:default}
.viewrow{display:flex;justify-content:space-between;align-items:center;margin-top:10px;gap:8px}
.viewrow .lbl{margin:0}
input[type=range]{width:100%;accent-color:var(--on)}
input[type=text],input[type=number]{flex:1;min-width:0;background:#0b0e13;color:var(--txt);border:1px solid var(--line);border-radius:10px;padding:9px 10px;font-size:15px}
#tmmin{flex:0 0 74px}
#pmwork,#pmbrk{flex:0 0 74px}
.timeval{font-variant-numeric:tabular-nums;font-size:18px;margin-left:auto;white-space:nowrap}
label.chk{display:flex;gap:8px;align-items:center;font-size:14px;margin:8px 0}
.slots{display:grid;grid-template-columns:repeat(2,1fr);gap:10px}
.slot{display:flex;flex-direction:column;gap:6px}
.slot canvas{width:100%;height:auto;aspect-ratio:2/1;border-radius:8px;border:1px solid var(--line);cursor:pointer;background:#04070b}
.slot button{width:100%;padding:6px;font-size:13px}
.animgrid{display:grid;grid-template-columns:repeat(3,1fr);gap:6px;margin-bottom:10px}
.pagegrid{display:grid;grid-template-columns:repeat(4,1fr);gap:6px}
.pagegrid button{padding:7px 4px;font-size:12px}
.exprgrid{display:grid;grid-template-columns:repeat(4,1fr);gap:6px}
.exprgrid button{padding:7px 4px;font-size:12px}
#dstat{font-size:11px;color:var(--mut);margin-top:8px;line-height:1.45}
</style></head><body>
<div class="wrap">
  <h1><span>ESP32 OLED Studio <small style="color:var(--mut);font-weight:400">128&times;64</small></span><span id="status">connecting...</span></h1>

  <div class="tabs">
    <button data-mode="draw">Draw</button>
    <button data-mode="text">Text</button>
    <button data-mode="anim">Animate</button>
  </div>

  <div class="card" style="padding:10px 12px">
    <div class="row" style="margin:0;gap:14px;flex-wrap:wrap;align-items:center">
      <span class="lbl" style="margin:0">Page <b id="dpage">--</b></span>
      <span class="lbl" style="margin:0">WiFi <b id="dwifi">--</b></span>
      <span class="lbl" style="margin:0">Alarm <b id="dalarm">--</b></span>
      <span class="lbl" style="margin:0">Heap <b id="dheap">--</b></span>
      <span style="flex:1"></span>
      <button id="alarmstop" hidden>Stop alarm</button>
      <button id="refreshsettings">Sync settings</button>
    </div>
    <div class="lbl" id="syncnote" style="margin:6px 0 0">--</div>
  </div>

  <div class="card">
    <canvas id="cv" class="screen" width="768" height="384"></canvas>
    <div class="viewrow">
      <span class="lbl">Live copy of the OLED. Preview style:</span>
      <span class="row" style="margin:0">
        <button data-style="oled">Pixels</button>
        <button data-style="led">LED matrix</button>
      </span>
    </div>
  </div>

  <div class="card">
    <div class="lbl">Device</div>
    <div class="pagegrid" id="pages"></div>
    <div class="lbl" id="dstat">--</div>
    <div class="row" style="margin:0;margin-top:8px">
      <button id="restart">Restart</button>
      <button id="weatherrefresh">Refresh weather</button>
    </div>
  </div>

  <div class="card">
    <div class="lbl">Face picker &mdash; <b id="exprname">--</b></div>
    <div class="row">
      <label class="lbl" style="margin:0"><input type="checkbox" id="exauto" style="width:auto"> Auto</label>
      <input type="number" id="exint" min="0" max="120" value="0" style="width:74px">
      <span class="lbl" style="margin:0">s between faces (0 = weather only)</span>
      <button id="exintset">Set</button>
    </div>
    <div class="exprgrid" id="exprs"></div>
  </div>

  <div id="p-draw">
    <div class="card">
      <div class="lbl">Tools</div>
      <div class="row" id="tools"></div>
      <div class="lbl">Brush size: <b id="brushv">1</b> px</div>
      <input type="range" id="brush" min="1" max="6" value="1">
    </div>
    <div class="card">
      <div class="lbl">Actions</div>
      <div class="row" id="ops"></div>
      <div class="lbl">Presets</div>
      <div class="row" id="presets"></div>
      <div class="lbl">Image (fitted to 128&times;64, dithered to black &amp; white, sent to the OLED)</div>
      <div class="row" style="align-items:center"><button id="imgbtn">Upload image...</button><input type="file" id="imgfile" accept="image/*" hidden><span class="lbl" id="imgnote" style="margin:0"></span></div>
    </div>
  </div>

  <div id="p-text" hidden>
    <div class="card">
      <div class="lbl">Text (letters, digits and symbols, up to 63 characters)</div>
      <div class="row"><input type="text" id="txt" maxlength="63" placeholder="Type something..."><button id="send">Send</button></div>
      <div class="lbl">Text size: <b id="tsizev">3</b></div>
      <input type="range" id="tsize" min="1" max="6" value="3">
      <label class="chk"><input type="checkbox" id="tscroll"> Always scroll (off = short text stays still, centred)</label>
      <div class="lbl">Scroll delay: <b id="tspdv">40</b> ms per step (lower = faster)</div>
      <input type="range" id="tspd" min="15" max="200" step="5" value="40">
    </div>
  </div>

  <div id="p-anim" hidden>
    <div class="card">
      <div class="lbl">Animations</div>
      <div class="animgrid" id="anims"></div>
      <div class="lbl">Step delay: <b id="aspdv">45</b> ms (lower = faster)</div>
      <input type="range" id="aspd" min="20" max="400" step="5" value="45">
    </div>
  </div>

  <div class="card">
    <div class="lbl">Saved slots (tap a picture to load it, Save stores what the screen shows now)</div>
    <div class="slots" id="slots"></div>
  </div>

  <div class="card">
    <div class="lbl">Stopwatch</div>
    <div class="row">
      <button id="swbtn">Start</button>
      <button id="swrst">Reset</button>
      <b class="timeval" id="swtime">00:00.00</b>
    </div>
    <div class="lbl">Timer</div>
    <div class="row">
      <input type="number" id="tmmin" min="1" max="120" value="5">
      <span class="lbl" style="margin:0">min</span>
      <button id="tmset">Set</button>
      <button id="tmbtn">Start</button>
      <button id="tmrst">Reset</button>
      <b class="timeval" id="tmtime">05:00</b>
    </div>
  </div>

  <div class="card">
    <div class="lbl">Focus (Pomodoro) &mdash; <b id="pmcnt">0</b> session(s) today</div>
    <div class="row">
      <input type="number" id="pmwork" min="1" max="120" value="25">
      <span class="lbl" style="margin:0">work</span>
      <input type="number" id="pmbrk" min="1" max="60" value="5">
      <span class="lbl" style="margin:0">break</span>
      <button id="pmset">Set</button>
    </div>
    <div class="row">
      <button id="pmbtn">Start</button>
      <button id="pmrst">Reset</button>
      <b class="timeval" id="pmtime">25:00</b>
      <span class="lbl" id="pmphase" style="margin:0"></span>
    </div>
  </div>

  <div class="card">
    <div class="lbl">OLED brightness: <b id="brv">80</b>%</div>
    <input type="range" id="bright" min="0" max="100" value="80">
  </div>

  <div class="card">
    <div class="lbl">Alarms</div>
    <div id="alarms"></div>
  </div>

  <div class="card">
    <div class="lbl">Quiet hours (mutes UI beeps)</div>
    <div class="row">
      <label class="lbl" style="margin:0"><input type="checkbox" id="qon" style="width:auto"> on</label>
      <input type="number" id="qs" min="0" max="23" value="22" style="width:70px">
      <span class="lbl" style="margin:0">to</span>
      <input type="number" id="qe" min="0" max="23" value="7" style="width:70px">
      <span class="lbl" style="margin:0">h</span>
    </div>
  </div>

  <div class="card">
    <div class="lbl">Time zone</div>
    <div class="row">
      <select id="tz"></select>
      <button id="tzsave">Apply</button>
    </div>
    <div class="lbl">Next event (countdown on the calendar page)</div>
    <div class="row">
      <input type="date" id="caldate" style="flex:1">
      <input id="callbl" placeholder="label" maxlength="18" style="flex:1">
      <button id="calsave">Set</button>
      <button id="calclr">Clear</button>
    </div>
  </div>

  <div class="card">
    <div class="lbl">Display &amp; alerts</div>
    <div class="row">
      <label class="lbl" style="margin:0"><input type="checkbox" id="night" style="width:auto"> dim at night</label>
    </div>
    <div class="row">
      <label class="lbl" style="margin:0"><input type="checkbox" id="rain" style="width:auto"> rain alert</label>
    </div>
    <div class="row">
      <button id="find">Find my device</button>
    </div>
  </div>

  <div class="card">
    <div class="lbl">Weather location &mdash; <b id="wplace">--</b></div>
    <div class="row">
      <input type="text" id="wcity" maxlength="40" placeholder="City name, e.g. Bengaluru">
      <button id="wsearch">Search</button>
    </div>
    <div class="lbl" id="wnote">Type a city and press Search. The device reloads the forecast for it.</div>
  </div>

  <div class="card">
    <div class="lbl">WiFi</div>
    <div class="row">
      <button onclick="location.href='/wifi'">Change WiFi network</button>
    </div>
    <div class="lbl">Firmware update (OTA)</div>
    <div class="row">
      <input type="file" id="otaf" accept=".bin" style="flex:1">
      <button id="otab">Upload</button>
    </div>
    <div class="lbl" id="otam"></div>
  </div>
</div>

<script>
const $=s=>document.querySelector(s),$$=s=>[...document.querySelectorAll(s)];
const W=128,H=64,S=6,N=W*H,RB=W/8,BYTES=RB*H,SLOTS=4;
const ANIMS=['Heartbeat','Rain','Scanner','Life','Ripple','Spiral','Starfield'];
const TOOLS=[['pen','Pen'],['eraser','Eraser'],['line','Line'],['rect','Rect'],['box','Box'],['circle','Circle'],['disc','Disc'],['fill','Fill']];
const PAGES=['EYES','CLOCK','ALARM','CALENDAR','STOPWATCH','TIMER','FOCUS','WI-FI','WEATHER','FORECAST','CANVAS','MOTION','SYSTEM','GAME'];
const FACES=['Normal','Happy','Angry','Surprised','Sleepy','Love','Wink','Confused','Crying','Cool','Starstruck','Bored','Excited','Suspicious','Dizzy','Shy','Smug','Anxious','Relieved','Proud','Curious','Playful','Grumpy','Hopeful'];
const LIT='#4db8ff',BG='#04070b';
let px=new Uint8Array(N),mode='draw',tool='pen',brush=1,style='oled';
let fv=-1,sv=-1,lastEdit=0,pushTimer=null,pushing=false,dirty=false,drag=null,polling=false,fbBusy=false,raf=0;
let swRun=false,swBase=0,swAt=0,tmState=0,tmBase=300000,tmAt=0,tmDur=300000;
let pmPhase=0,pmPaused=false,pmBase=0,pmAt=0,pmWork=1500000,pmBrk=300000;
try{style=localStorage.getItem('style')||'oled'}catch(_){}

/* ---------- screen drawing ---------- */
const cv=$('#cv'),ctx=cv.getContext('2d');
function drawAll(){
  ctx.fillStyle=BG;ctx.fillRect(0,0,cv.width,cv.height);
  if(style==='led'){
    ctx.fillStyle='#18202a';ctx.beginPath();
    for(let i=0;i<N;i++)if(!px[i])ctx.rect((i%W)*S+2,((i/W)|0)*S+2,2,2);
    ctx.fill();
    ctx.fillStyle=LIT;ctx.beginPath();
    for(let i=0;i<N;i++)if(px[i]){const cx=(i%W)*S+S/2,cy=((i/W)|0)*S+S/2;ctx.moveTo(cx+2.5,cy);ctx.arc(cx,cy,2.5,0,6.2832)}
    ctx.fill();
  }else{
    ctx.fillStyle=LIT;ctx.beginPath();
    for(let i=0;i<N;i++)if(px[i])ctx.rect((i%W)*S,((i/W)|0)*S,S,S);
    ctx.fill();
  }
}
function redraw(){if(!raf)raf=requestAnimationFrame(()=>{raf=0;drawAll()})}
function setStyle(s){style=s;try{localStorage.setItem('style',s)}catch(_){}
  $$('[data-style]').forEach(b=>b.classList.toggle('active',b.dataset.style===s));redraw()}
$$('[data-style]').forEach(b=>b.onclick=()=>setStyle(b.dataset.style));

/* ---------- pixel buffer <-> device bytes ---------- */
function pack(){const o=new Uint8Array(BYTES);for(let i=0;i<N;i++)if(px[i])o[((i/W)|0)*RB+((i%W)>>3)]|=0x80>>(i&7);return o}
function unpack(a){for(let i=0;i<N;i++)px[i]=(a[((i/W)|0)*RB+((i%W)>>3)]&(0x80>>(i&7)))?1:0}
const toHex=()=>Array.from(pack(),v=>v.toString(16).padStart(2,'0')).join('').toUpperCase();

/* ---------- drawing primitives ---------- */
const put=(x,y,v)=>{if(x>=0&&y>=0&&x<W&&y<H)px[y*W+x]=v};
function stamp(x,y,v){const o=(brush-1)>>1;for(let j=0;j<brush;j++)for(let i=0;i<brush;i++)put(x-o+i,y-o+j,v)}
function line(x0,y0,x1,y1,v){
  const dx=Math.abs(x1-x0),dy=-Math.abs(y1-y0),sx=x0<x1?1:-1,sy=y0<y1?1:-1;let e=dx+dy;
  for(;;){stamp(x0,y0,v);if(x0===x1&&y0===y1)break;const e2=2*e;if(e2>=dy){e+=dy;x0+=sx}if(e2<=dx){e+=dx;y0+=sy}}
}
function rect(x0,y0,x1,y1,v,fill){
  const a=Math.min(x0,x1),b=Math.max(x0,x1),c=Math.min(y0,y1),d=Math.max(y0,y1);
  if(fill){for(let y=c;y<=d;y++)for(let x=a;x<=b;x++)put(x,y,v)}
  else{line(a,c,b,c,v);line(a,d,b,d,v);line(a,c,a,d,v);line(b,c,b,d,v)}
}
function circle(cx,cy,x1,y1,v,fill){
  const r=Math.round(Math.hypot(x1-cx,y1-cy));
  if(fill){for(let dy=-r;dy<=r;dy++){const dx=Math.floor(Math.sqrt(r*r-dy*dy));for(let x=-dx;x<=dx;x++)put(cx+x,cy+dy,v)}return}
  let x=r,y=0,e=1-r;
  while(x>=y){
    for(const [a,b] of [[x,y],[y,x],[-y,x],[-x,y],[-x,-y],[-y,-x],[y,-x],[x,-y]])stamp(cx+a,cy+b,v);
    y++;if(e<0)e+=2*y+1;else{x--;e+=2*(y-x)+1}
  }
}
function flood(x,y,v){
  const t=px[y*W+x];if(t===v)return;
  const st=[y*W+x];
  while(st.length){
    const i=st.pop();if(px[i]!==t)continue;px[i]=v;
    const cx=i%W,cy=(i/W)|0;
    if(cx>0)st.push(i-1);if(cx<W-1)st.push(i+1);if(cy>0)st.push(i-W);if(cy<H-1)st.push(i+W);
  }
}
function shape(d,x,y){
  if(tool==='line')line(d.x0,d.y0,x,y,1);
  else if(tool==='rect')rect(d.x0,d.y0,x,y,1,false);
  else if(tool==='box')rect(d.x0,d.y0,x,y,1,true);
  else if(tool==='circle')circle(d.x0,d.y0,x,y,1,false);
  else if(tool==='disc')circle(d.x0,d.y0,x,y,1,true);
}

/* ---------- pointer input ---------- */
const clampX=x=>Math.max(0,Math.min(W-1,x)),clampY=y=>Math.max(0,Math.min(H-1,y));
function pos(e){const r=cv.getBoundingClientRect();return[clampX(Math.floor((e.clientX-r.left)/r.width*W)),clampY(Math.floor((e.clientY-r.top)/r.height*H))]}
cv.addEventListener('pointerdown',e=>{
  if(mode!=='draw')return;
  e.preventDefault();
  try{cv.setPointerCapture(e.pointerId)}catch(_){}
  const [x,y]=pos(e);
  lastEdit=Date.now();
  if(tool==='fill'){flood(x,y,px[y*W+x]?0:1);redraw();schedulePush();return}
  const freehand=tool==='pen'||tool==='eraser';
  drag={x0:x,y0:y,lx:x,ly:y,base:freehand?null:px.slice(),v:tool==='eraser'?0:1};
  if(freehand)stamp(x,y,drag.v);else shape(drag,x,y);
  redraw();schedulePush();
});
cv.addEventListener('pointermove',e=>{
  if(!drag)return;
  const [x,y]=pos(e);
  if(!drag.base){line(drag.lx,drag.ly,x,y,drag.v);drag.lx=x;drag.ly=y}
  else{px.set(drag.base);shape(drag,x,y)}
  lastEdit=Date.now();redraw();
  if(!drag.base)schedulePush();
});
const endDrag=()=>{if(!drag)return;const shp=!!drag.base;drag=null;lastEdit=Date.now();if(shp)schedulePush()};
cv.addEventListener('pointerup',endDrag);
cv.addEventListener('pointercancel',endDrag);

/* ---------- talking to the ESP32 ---------- */
async function api(path,o={}){
  try{
    const r=await fetch(path,{cache:'no-store'});
    if(!r.ok){$('#status').textContent='error '+r.status;return false}
    // Some commands (alarm, quiet, tz, calendar...) reply with plain "OK",
    // others reply with the full JSON state. Accept both instead of treating
    // a successful plain-text reply as an offline device.
    const ct=r.headers.get('content-type')||'';
    if(ct.indexOf('json')>=0)await applyState(await r.json(),o);
    else await r.text();
    $('#status').textContent='connected';
    return true;
  }catch(e){$('#status').textContent='offline';return false}
}
function schedulePush(){
  lastEdit=Date.now();
  if(pushing){dirty=true;return}
  if(pushTimer)return;
  pushTimer=setTimeout(doPush,70);
}
async function doPush(){
  pushTimer=null;pushing=true;dirty=false;
  try{
    const r=await fetch('/api/draw',{method:'POST',headers:{'Content-Type':'text/plain'},body:toHex(),cache:'no-store'});
    if(!r.ok)throw new Error(r.status);
    await applyState(await r.json(),{noFb:true});
    $('#status').textContent='connected';
  }catch(e){$('#status').textContent='offline'}
  pushing=false;
  if(dirty){dirty=false;schedulePush()}
}
async function flush(){
  if(pushTimer){clearTimeout(pushTimer);pushTimer=null;await doPush()}
  while(pushing)await new Promise(r=>setTimeout(r,20));
}
async function fetchFb(ver){
  if(fbBusy)return;fbBusy=true;
  try{
    const r=await fetch('/api/fb',{cache:'no-store'});
    if(r.ok){const b=await r.arrayBuffer();if(b.byteLength===BYTES&&!drag){unpack(new Uint8Array(b));fv=ver;redraw()}}
  }catch(_){}
  fbBusy=false;
}
async function loadSlots(){
  const cvs=$$('.slot canvas');
  for(let i=0;i<SLOTS;i++){
    try{
      const r=await fetch('/api/slot?i='+i,{cache:'no-store'});
      const a=new Uint8Array(await r.arrayBuffer());
      const g=cvs[i].getContext('2d'),im=g.createImageData(W,H);
      for(let p=0;p<N;p++){
        const on=a[((p/W)|0)*RB+((p%W)>>3)]&(0x80>>(p&7)),o=p*4;
        im.data[o]=on?77:4;im.data[o+1]=on?184:7;im.data[o+2]=on?255:11;im.data[o+3]=255;
      }
      g.putImageData(im,0,0);
    }catch(_){}
  }
}
async function poll(){
  if(polling)return;polling=true;
  try{
    const r=await fetch('/api/state'+(document.visibilityState==='visible'?'?v=1':''),{cache:'no-store'});
    await applyState(await r.json(),{});
    $('#status').textContent='connected';
  }catch(e){$('#status').textContent='offline'}
  polling=false;
}

/* ---------- apply state from the device ---------- */
function setSlider(id,labelId,val){
  const el=$(id);
  if(document.activeElement!==el){el.value=val;$(labelId).textContent=val}
}
const fmtUptime=sec=>{
  const d=Math.floor(sec/86400),h=Math.floor((sec%86400)/3600),m=Math.floor((sec%3600)/60);
  if(d>0)return d+'d '+h+'h';
  if(h>0)return h+'h '+m+'m';
  return m+'m';
};
async function applyState(s,o){
  mode=s.mode;
  $$('.tabs button').forEach(b=>b.classList.toggle('active',b.dataset.mode===mode));
  $('#p-draw').hidden=mode!=='draw';
  $('#p-text').hidden=mode!=='text';
  $('#p-anim').hidden=mode!=='anim';
  cv.classList.toggle('ro',mode!=='draw');

  setSlider('#bright','#brv',s.bright);
  setSlider('#tspd','#tspdv',s.tspeed);
  setSlider('#aspd','#aspdv',s.aspeed);
  setSlider('#tsize','#tsizev',s.tsize);
  if(document.activeElement!==$('#tscroll'))$('#tscroll').checked=!!s.tscroll;
  if(document.activeElement!==$('#txt')&&!$('#txt').dataset.set){$('#txt').value=s.text;$('#txt').dataset.set=1}
  $$('#anims button').forEach((b,i)=>b.classList.toggle('active',mode==='anim'&&i===s.anim));

  if(s.sv!==sv){sv=s.sv;loadSlots()}

  if(s.fv!==fv){
    if(o.noFb){fv=s.fv}
    else if(o.force||(!drag&&!pushing&&!pushTimer&&Date.now()-lastEdit>800))await fetchFb(s.fv);
  }

  swRun=!!s.swRun;
  swBase=s.swMs||0;
  swAt=Date.now();
  tmState=s.tmState|0;
  tmBase=s.tmRemain||0;
  tmAt=Date.now();
  tmDur=s.tmDur||0;
  if(document.activeElement!==$('#tmmin'))$('#tmmin').value=Math.max(1,Math.round(tmDur/60000));

  pmPhase=s.pmPhase|0;
  pmPaused=!!s.pmPaused;
  pmBase=s.pmRemain||0;
  pmAt=Date.now();
  pmWork=s.pmWork||1500000;
  pmBrk=s.pmBrk||300000;
  $('#pmcnt').textContent=s.pmCount|0;
  if(document.activeElement!==$('#pmwork'))$('#pmwork').value=Math.max(1,Math.round(pmWork/60000));
  if(document.activeElement!==$('#pmbrk'))$('#pmbrk').value=Math.max(1,Math.round(pmBrk/60000));

  // Live device strip: current page, signal strength and alarm state.
  if(s.page)$('#dpage').textContent=s.page;
  if(s.heap!==undefined)$('#dheap').textContent=Math.round(s.heap/1024)+' KB';
  if(s.rssi!==undefined){
    const db=s.rssi|0;
    $('#dwifi').textContent=db?Math.max(0,Math.min(100,2*(db+100)))+'% ('+db+' dBm)':'not connected';
  }

  // Page switcher + expression picker highlights.
  if(s.pageIdx!==undefined){
    $$('#pages button').forEach((b,i)=>b.classList.toggle('active',i===(s.pageIdx|0)));
  }
  if(s.expr!==undefined){
    $('#exprname').textContent=s.exprName||FACES[s.expr|0]||'--';
    $$('#exprs button').forEach((b,i)=>b.classList.toggle('active',i===(s.expr|0)));
    if(document.activeElement!==$('#exauto'))$('#exauto').checked=!!s.exprAuto;
    if(document.activeElement!==$('#exint'))$('#exint').value=s.exprInt|0;
  }
  if(s.ip!==undefined){
    const ip=(s.ip&&s.ip!=='0.0.0.0')?s.ip:'offline';
    const up=fmtUptime(s.uptime|0);
    const chip=(typeof s.chipC==='number')?s.chipC.toFixed(1):'--';
    const hk=s.heap?Math.round(s.heap/1024)+'K':'--';
    $('#dstat').textContent=ip+' | up '+up+' | chip '+chip+' C | heap '+hk+' | '+(s.reset||'?')+' | v'+(s.fw||'?');
  }

  const sn=s.alarmSnooze|0;
  if(s.alarmRing){
    $('#dalarm').textContent='RINGING';
    $('#alarmstop').hidden=false;
  }else if(sn>0){
    $('#dalarm').textContent='snoozed '+Math.ceil(sn/60000)+' min';
    $('#alarmstop').hidden=true;
  }else{
    $('#dalarm').textContent='idle';
    $('#alarmstop').hidden=true;
  }
}

/* ---------- controls ---------- */
$$('.tabs button').forEach(b=>b.onclick=async()=>{await flush();lastEdit=0;api('/api/mode?m='+b.dataset.mode,{force:true})});

/* ---------- device dashboard: page switcher + face picker ---------- */
PAGES.forEach((n,i)=>{
  const b=document.createElement('button');
  b.textContent=n;
  b.onclick=()=>api('/api/page?i='+i,{noFb:true});
  $('#pages').appendChild(b);
});
FACES.forEach((n,i)=>{
  const b=document.createElement('button');
  b.textContent=n;
  b.onclick=()=>api('/api/expression?i='+i,{noFb:true});
  $('#exprs').appendChild(b);
});
$('#exauto').onchange=()=>api('/api/expression?auto='+($('#exauto').checked?1:0),{noFb:true});
$('#exintset').onclick=()=>{
  const n=Math.max(0,Math.min(120,parseInt($('#exint').value,10)||0));
  api('/api/expression?auto=1&int='+n,{noFb:true});
};
$('#restart').onclick=async()=>{if(!confirm('Restart the assistant?'))return;try{await fetch('/api/restart',{method:'POST',cache:'no-store'})}catch(e){}};
$('#weatherrefresh').onclick=()=>api('/api/weather?refresh=1',{noFb:true});

$('#wsearch').onclick=async()=>{
  const c=$('#wcity').value.trim();
  if(!c){$('#wnote').textContent='Type a city first.';return}
  $('#wnote').textContent='Searching for "'+c+'"...';
  try{
    const r=await fetch('/api/weather?city='+encodeURIComponent(c),{cache:'no-store'});
    const j=await r.json();
    if(j.ok){
      $('#wplace').textContent=j.name;
      $('#wnote').textContent='Set to '+j.name+(j.country?', '+j.country:'')+' - refreshing forecast.';
      $('#wcity').value='';
    }else{
      $('#wnote').textContent='Not found: '+(j.error||'unknown error');
    }
  }catch(e){$('#wnote').textContent='Search failed (device offline?)'}
};
$('#wcity').addEventListener('keydown',e=>{if(e.key==='Enter')$('#wsearch').click()});

for(const [id,name] of TOOLS){
  const b=document.createElement('button');b.textContent=name;b.dataset.tool=id;
  b.onclick=()=>{tool=id;$$('#tools button').forEach(x=>x.classList.toggle('active',x===b))};
  $('#tools').appendChild(b);
}
$('#tools').firstChild.classList.add('active');
$('#brush').oninput=e=>{brush=+e.target.value;$('#brushv').textContent=brush};

const clr=()=>px.fill(0);
function shift(dx,dy){const n=new Uint8Array(N);for(let y=0;y<H;y++)for(let x=0;x<W;x++)n[((y+dy+H)%H)*W+((x+dx+W)%W)]=px[y*W+x];px=n}
const OPS={
  Clear:clr,
  Fill:()=>px.fill(1),
  Invert:()=>{px=px.map(v=>v?0:1)},
  '\u2190':()=>shift(-1,0),'\u2192':()=>shift(1,0),'\u2191':()=>shift(0,-1),'\u2193':()=>shift(0,1),
  'Flip H':()=>{const n=new Uint8Array(N);for(let y=0;y<H;y++)for(let x=0;x<W;x++)n[y*W+(W-1-x)]=px[y*W+x];px=n},
  'Flip V':()=>{const n=new Uint8Array(N);for(let y=0;y<H;y++)for(let x=0;x<W;x++)n[(H-1-y)*W+x]=px[y*W+x];px=n}
};
for(const [name,fn] of Object.entries(OPS)){
  const b=document.createElement('button');b.textContent=name;
  b.onclick=()=>{fn();redraw();schedulePush()};
  $('#ops').appendChild(b);
}

function withBrush(n,fn){const b=brush;brush=n;fn();brush=b}
const PRESETS={
  Heart:()=>{clr();const s=22;for(let y=0;y<H;y++)for(let x=0;x<W;x++){const u=(x-64)/s,v=-(y-34)/s,a=u*u+v*v-1;if(a*a*a-u*u*v*v*v<=0)px[y*W+x]=1}},
  Smile:()=>{clr();withBrush(2,()=>{circle(64,32,92,32,1,false);for(let k=0;k<=40;k++){const a=0.35+k*(Math.PI-0.7)/40;stamp(Math.round(64+16*Math.cos(a)),Math.round(36+16*Math.sin(a)),1)}});circle(52,24,56,24,1,true);circle(76,24,80,24,1,true)},
  Eyes:()=>{clr();for(const cx of [38,90])for(let y=0;y<H;y++)for(let x=0;x<W;x++){const a=(x-cx)/20,b=(y-32)/22;if(a*a+b*b<=1)px[y*W+x]=1}
    for(const cx of [44,96])circle(cx,25,cx+5,25,0,true)},
  Frame:()=>{clr();withBrush(2,()=>rect(0,0,W-1,H-1,1,false))},
  Checker:()=>{for(let y=0;y<H;y++)for(let x=0;x<W;x++)px[y*W+x]=((x>>2)+(y>>2))&1}
};
for(const [name,fn] of Object.entries(PRESETS)){
  const b=document.createElement('button');b.textContent=name;
  b.onclick=()=>{fn();redraw();schedulePush()};
  $('#presets').appendChild(b);
}

/* image import: fit, grayscale, Floyd-Steinberg dither */
$('#imgbtn').onclick=()=>$('#imgfile').click();
$('#imgfile').onchange=e=>{
  const f=e.target.files[0];if(!f)return;
  const img=new Image(),url=URL.createObjectURL(f);
  img.onload=()=>{
    const c=document.createElement('canvas');c.width=W;c.height=H;
    const g=c.getContext('2d');g.fillStyle='#000';g.fillRect(0,0,W,H);
    const sc=Math.min(W/img.width,H/img.height),w=img.width*sc,h=img.height*sc;
    g.drawImage(img,(W-w)/2,(H-h)/2,w,h);
    const d=g.getImageData(0,0,W,H).data,gr=new Float32Array(N);
    for(let i=0;i<N;i++)gr[i]=0.299*d[i*4]+0.587*d[i*4+1]+0.114*d[i*4+2];
    for(let y=0;y<H;y++)for(let x=0;x<W;x++){
      const i=y*W+x,old=gr[i],nw=old<128?0:255,er=old-nw;
      px[i]=nw?1:0;
      if(x+1<W)gr[i+1]+=er*7/16;
      if(y+1<H){if(x>0)gr[i+W-1]+=er*3/16;gr[i+W]+=er*5/16;if(x+1<W)gr[i+W+1]+=er/16}
    }
    URL.revokeObjectURL(url);redraw();schedulePush();
    $('#imgnote').textContent='Image sent to the OLED. Use a saved slot to keep it.';
  };
  img.onerror=()=>URL.revokeObjectURL(url);
  img.src=url;e.target.value='';
};

ANIMS.forEach((n,i)=>{
  const b=document.createElement('button');b.textContent=n;
  b.onclick=()=>api('/api/anim?id='+i,{force:true});
  $('#anims').appendChild(b);
});

for(let i=0;i<SLOTS;i++){
  const d=document.createElement('div');d.className='slot';
  d.innerHTML='<canvas width="128" height="64"></canvas><button>Save here</button>';
  d.querySelector('canvas').onclick=async()=>{await flush();lastEdit=0;api('/api/load?i='+i,{force:true})};
  d.querySelector('button').onclick=async()=>{await flush();if(!(await api('/api/save?i='+i,{noFb:true})))alert('Could not save to flash.')};
  $('#slots').appendChild(d);
}

const throttle=(fn,ms)=>{let t=0,p=null;return(...a)=>{const n=Date.now();if(n-t>ms){t=n;fn(...a)}else{clearTimeout(p);p=setTimeout(()=>{t=Date.now();fn(...a)},ms)}}};
const sendText=()=>api('/api/text?t='+encodeURIComponent($('#txt').value)+'&speed='+$('#tspd').value+'&size='+$('#tsize').value+'&scroll='+($('#tscroll').checked?1:0),{noFb:true});
$('#send').onclick=sendText;
$('#txt').addEventListener('keydown',e=>{if(e.key==='Enter')sendText()});
const sendTSpeed=throttle(v=>api('/api/text?speed='+v,{noFb:true}),120);
$('#tspd').oninput=e=>{$('#tspdv').textContent=e.target.value;sendTSpeed(e.target.value)};
const sendTSize=throttle(v=>api('/api/text?size='+v,{noFb:true}),120);
$('#tsize').oninput=e=>{$('#tsizev').textContent=e.target.value;sendTSize(e.target.value)};
$('#tscroll').onchange=e=>api('/api/text?scroll='+(e.target.checked?1:0),{noFb:true});
const sendASpeed=throttle(v=>api('/api/anim?speed='+v,{noFb:true}),120);
$('#aspd').oninput=e=>{$('#aspdv').textContent=e.target.value;sendASpeed(e.target.value)};
const sendBright=throttle(v=>api('/api/bright?v='+v,{noFb:true}),120);
$('#bright').oninput=e=>{$('#brv').textContent=e.target.value;sendBright(e.target.value)};

/* ---------- stopwatch / timer ---------- */
const fmtSw=ms=>{
  const s=Math.floor(ms/1000),m=Math.floor(s/60),ss=s%60,cs=Math.floor((ms%1000)/10);
  return String(m).padStart(2,'0')+':'+String(ss).padStart(2,'0')+'.'+String(cs).padStart(2,'0');
};
const fmtTm=ms=>{
  const s=Math.ceil(ms/1000),m=Math.floor(s/60),ss=s%60;
  return String(m).padStart(2,'0')+':'+String(ss).padStart(2,'0');
};
function toolsTick(){
  const now=Date.now();
  const swMs=swBase+(swRun?now-swAt:0);
  $('#swtime').textContent=fmtSw(swMs);

  let rem=tmBase;
  if(tmState===1)rem=Math.max(0,tmBase-(now-tmAt));
  if(tmState===3||(tmState===1&&rem<=0))$('#tmtime').textContent='TIME UP';
  else $('#tmtime').textContent=fmtTm(rem);

  $('#swbtn').textContent=swRun?'Stop':'Start';
  $('#tmbtn').textContent=tmState===1?'Pause':(tmState===2?'Resume':(tmState===3?'Reset':'Start'));

  let pmRem=pmBase;
  if(pmPhase!==0&&!pmPaused)pmRem=Math.max(0,pmBase-(now-pmAt));
  if(pmPhase===0){
    const m=Math.round(pmWork/60000);
    $('#pmtime').textContent=String(m).padStart(2,'0')+':00';
  }else{
    $('#pmtime').textContent=fmtTm(pmRem);
  }
  $('#pmphase').textContent=pmPhase===0?'':(pmPaused?'PAUSED':(pmPhase===1?'WORK':'BREAK'));
  $('#pmbtn').textContent=(pmPhase===0||pmPaused)?'Start':'Pause';
}
$('#swbtn').onclick=()=>api('/api/stopwatch?cmd=toggle',{noFb:true});
$('#swrst').onclick=()=>api('/api/stopwatch?cmd=reset',{noFb:true});
$('#tmset').onclick=()=>{const mins=Math.max(1,Math.min(120,parseInt($('#tmmin').value,10)||5));api('/api/timer?cmd=set&sec='+(mins*60),{noFb:true})};
$('#tmbtn').onclick=()=>api('/api/timer?cmd=toggle',{noFb:true});
$('#tmrst').onclick=()=>api('/api/timer?cmd=reset',{noFb:true});
$('#pmbtn').onclick=()=>api('/api/focus?cmd=toggle',{noFb:true});
$('#pmrst').onclick=()=>api('/api/focus?cmd=reset',{noFb:true});
$('#pmset').onclick=()=>{
  const w=Math.max(1,Math.min(120,parseInt($('#pmwork').value,10)||25));
  const b=Math.max(1,Math.min(60,parseInt($('#pmbrk').value,10)||5));
  api('/api/focus?work='+(w*60)+'&brk='+(b*60),{noFb:true});
};
setInterval(toolsTick,50);

/* ---------- device settings ---------- */
const DAYOPTS=[['all','Every day'],['wd','Weekdays'],['we','Weekends']];
function alarmRow(i,a){
  const opts=DAYOPTS.map(([v,t])=>`<option value="${v}"${a.d===v?' selected':''}>${t}</option>`).join('');
  return `<div class="row"><b style="width:1.1em">${i+1}</b>`+
    `<input type="number" min="0" max="23" value="${a.h}" data-a="${i}" data-f="h" style="width:64px">`+
    `<span class="lbl" style="margin:0">:</span>`+
    `<input type="number" min="0" max="59" value="${a.m}" data-a="${i}" data-f="m" style="width:64px">`+
    `<select data-a="${i}" data-f="d">${opts}</select>`+
    `<label class="lbl" style="margin:0"><input type="checkbox" data-a="${i}" data-f="e" ${a.e?'checked':''} style="width:auto"></label>`+
    `<button data-a="${i}" data-f="s">Save</button></div>`;
}
let settingsSig='',settingsBusy=false,settingsDirty=false;
function settingsFocused(){
  const a=document.activeElement;
  if(!a)return false;
  if(a.closest&&a.closest('#alarms'))return true;
  return ['qon','qs','qe','tz','caldate','callbl','night','rain'].includes(a.id);
}
async function loadSettings(force){
  if(settingsBusy)return;
  // Never clobber a value the person is typing, and never drop unsaved edits.
  if(!force&&(settingsDirty||settingsFocused()))return;
  settingsBusy=true;
  try{
    const r=await fetch('/api/settings',{cache:'no-store'});
    if(!r.ok)throw new Error(r.status);
    const j=await r.json();
    const sig=JSON.stringify(j);
    if(sig!==settingsSig){
      settingsSig=sig;
      $('#alarms').innerHTML=j.alarms.map((a,i)=>alarmRow(i,a)).join('');
      $$('#alarms button').forEach(b=>b.onclick=()=>saveAlarm(+b.dataset.a));
      $('#qon').checked=j.quiet.on;$('#qs').value=j.quiet.s;$('#qe').value=j.quiet.e;
      $('#tz').innerHTML=j.tz.map((t,i)=>`<option value="${i}"${i===j.tzIdx?' selected':''}>${t}</option>`).join('');
      if(j.event.day){
        const d=new Date(j.event.day*86400000);
        $('#caldate').value=d.toISOString().slice(0,10);
      }else $('#caldate').value='';
      if(document.activeElement!==$('#callbl'))$('#callbl').value=j.event.label||'';
      $('#night').checked=j.night;$('#rain').checked=j.rain;
      if(j.place)$('#wplace').textContent=j.place;
      settingsDirty=false;
    }
    $('#syncnote').textContent='settings synced '+new Date().toLocaleTimeString();
  }catch(e){$('#syncnote').textContent='sync failed (device offline?)'}
  finally{settingsBusy=false}
}
// Send a change, then pull the authoritative values straight back from the
// device so the page always mirrors what was actually stored.
const pushSetting=u=>{settingsDirty=false;settingsSig='';api(u,{noFb:true}).then(()=>loadSettings(true))};
function saveAlarm(i){
  const g=f=>document.querySelector('[data-a="'+i+'"][data-f="'+f+'"]');
  pushSetting('/api/alarm?i='+i+'&h='+g('h').value+'&m='+g('m').value+
      '&d='+g('d').value+'&e='+(g('e').checked?1:0));
}
$('#qon').onchange=()=>pushSetting('/api/quiet?on='+($('#qon').checked?1:0));
$('#qs').onchange=()=>pushSetting('/api/quiet?on='+($('#qon').checked?1:0)+'&s='+$('#qs').value+'&e='+$('#qe').value);
$('#qe').onchange=$('#qs').onchange;
$('#tzsave').onclick=()=>pushSetting('/api/tz?i='+$('#tz').value);
$('#calsave').onclick=()=>{
  const v=$('#caldate').value;
  if(!v){alert('Pick a date first');return}
  const day=Math.floor(Date.UTC(+v.slice(0,4),+v.slice(5,7)-1,+v.slice(8,10))/86400000);
  pushSetting('/api/calendar?day='+day+'&label='+encodeURIComponent($('#callbl').value));
};
$('#calclr').onclick=()=>pushSetting('/api/calendar?day=0');
$('#night').onchange=()=>pushSetting('/api/night?on='+($('#night').checked?1:0));
$('#rain').onchange=()=>pushSetting('/api/rain?on='+($('#rain').checked?1:0));
$('#find').onclick=()=>api('/api/find',{noFb:true});
$('#refreshsettings').onclick=()=>{settingsDirty=false;loadSettings(true)};
$('#alarmstop').onclick=async()=>{
  try{await fetch('/api/alarmstop',{cache:'no-store'})}catch(e){}
  settingsDirty=false;loadSettings(true);poll();
};
// Any edit marks the panel unsaved so the periodic sync cannot overwrite it.
const markSettingsDirty=()=>{settingsDirty=true;$('#syncnote').textContent='unsaved changes - press Save'};
['#qon','#qs','#qe','#tz','#caldate','#callbl','#night','#rain'].forEach(s=>{
  const el=$(s);
  if(el)for(const ev of ['input','change'])el.addEventListener(ev,markSettingsDirty);
});
document.addEventListener('input',e=>{if(e.target.closest&&e.target.closest('#alarms'))markSettingsDirty()});
document.addEventListener('change',e=>{if(e.target.closest&&e.target.closest('#alarms'))markSettingsDirty()});
$('#otab').onclick=async()=>{
  const f=$('#otaf').files[0];
  if(!f){alert('Pick a .bin file first');return}
  const fd=new FormData();fd.append('f',f, f.name);
  $('#otam').textContent='Uploading...';
  try{
    const r=await fetch('/api/ota',{method:'POST',body:fd});
    $('#otam').textContent=await r.text();
  }catch(e){$('#otam').textContent='Upload failed: '+e}
};
loadSettings(true);
// Keep the alarm/quiet/tz/calendar panel in step with changes made on the
// device itself (button presses) or in another browser tab.
setInterval(()=>{if(document.visibilityState==='visible')loadSettings(false)},5000);
document.addEventListener('visibilitychange',()=>{
  if(document.visibilityState==='visible'){loadSettings(true);poll()}
});

setStyle(style);drawAll();
// Poll fast while the page is visible. A background tab only needs an
// occasional refresh, which keeps WiFi traffic (and battery use) down.
(async function loop(){
  await poll();
  const hidden=document.visibilityState!=='visible';
  setTimeout(loop,hidden?5000:(mode==='draw'?600:200));
})();
</script></body></html>)rawliteral";

// =====================================================
// WEB API
// =====================================================

const char* matrixModeName() {
  if (matrixMode == MX_TEXT) return "text";
  if (matrixMode == MX_ANIM) return "anim";
  return "draw";
}

// Short, human-readable reset cause for the dashboard and /api/status.
const char* resetReasonText() {
  switch (esp_reset_reason()) {
    case ESP_RST_POWERON:  return "power-on";
    case ESP_RST_EXT:      return "external";
    case ESP_RST_SW:       return "software";
    case ESP_RST_PANIC:    return "panic";
    case ESP_RST_INT_WDT:  return "int wdt";
    case ESP_RST_TASK_WDT: return "task wdt";
    case ESP_RST_WDT:      return "watchdog";
    case ESP_RST_DEEPSLEEP:return "deep sleep";
    case ESP_RST_BROWNOUT: return "brownout";
    case ESP_RST_SDIO:     return "sdio";
    default:               return "unknown";
  }
}

void sendState() {
  char buf[1280];   // headroom for text, location and the dashboard fields
  char textEsc[2 * MATRIX_TEXT_MAX + 4];
  char placeEsc[2 * sizeof(weatherPlace) + 4];
  char ip[16];

  jsonEscape(matrixText, textEsc, sizeof(textEsc));
  jsonEscape(weatherPlace, placeEsc, sizeof(placeEsc));

  IPAddress addr = WiFi.localIP();
  snprintf(ip, sizeof(ip), "%u.%u.%u.%u", addr[0], addr[1], addr[2], addr[3]);

  unsigned long now = millis();

  // Live device info for the web page. Snooze time is sent as remaining ms so
  // the browser does not depend on the device's millis() origin.
  long snoozeLeft = (long)(alarmSnoozeUntil - now);
  if (snoozeLeft < 0) snoozeLeft = 0;

  const char* pageName = ((unsigned)currentPage < (unsigned)PAGE_COUNT)
                       ? pageNames[currentPage] : "?";
  int rssi = (WiFi.status() == WL_CONNECTED) ? WiFi.RSSI() : 0;

  // During a blink the new face is queued but not current yet. Report the
  // target so the picker highlights the button that was just pressed.
  Expression shownExpression = expressionChangePending ? pendingExpression : currentExpression;

  snprintf(buf, sizeof(buf),
    "{\"mode\":\"%s\",\"bright\":%d,\"text\":\"%s\","
    "\"tspeed\":%u,\"aspeed\":%u,\"anim\":%u,\"tsize\":%u,\"tscroll\":%d,"
    "\"fv\":%lu,\"sv\":%lu,"
    "\"swRun\":%d,\"swMs\":%lu,\"tmState\":%d,\"tmRemain\":%lu,\"tmDur\":%lu,"
    "\"pmPhase\":%d,\"pmPaused\":%d,\"pmRemain\":%lu,\"pmCount\":%u,"
    "\"pmWork\":%lu,\"pmBrk\":%lu,"
    "\"page\":\"%s\",\"rssi\":%d,\"alarmRing\":%d,\"alarmSnooze\":%lu,"
    "\"heap\":%u,\"minHeap\":%u,\"pageIdx\":%u,\"ip\":\"%s\","
    "\"uptime\":%lu,\"chipC\":%.1f,\"reset\":\"%s\",\"fw\":\"%s\","
    "\"expr\":%u,\"exprName\":\"%s\",\"exprAuto\":%d,\"exprInt\":%u,"
    "\"place\":\"%s\"}",
    matrixModeName(), brightnessPercent(), textEsc,
    (unsigned)textSpeedMs, (unsigned)animSpeedMs, (unsigned)currentAnim,
    (unsigned)textSizeSetting, textAlwaysScroll ? 1 : 0,
    (unsigned long)frameVersion, (unsigned long)slotVersion,
    stopwatchRunning ? 1 : 0, stopwatchElapsed(now),
    (int)timerState, timerRemaining(now), timerDurationMs,
    (int)pomoPhase, pomoPaused ? 1 : 0, pomoRemaining(now),
    (unsigned)pomoDoneToday, pomoWorkMs, pomoBreakMs,
    pageName, rssi, alarmRinging ? 1 : 0, (unsigned long)snoozeLeft,
    (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getMinFreeHeap(),
    (unsigned)currentPage, ip,
    (unsigned long)(now / 1000UL), temperatureRead(), resetReasonText(), FW_VERSION,
    (unsigned)shownExpression, expressionNames[shownExpression],
    expressionAuto ? 1 : 0, (unsigned)expressionIntervalSec, placeEsc);

  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", buf);
}

// Any command from the browser counts as activity (wakes the device).
// Commands that change what is shown also bring the CANVAS page up.
static void webActivity(bool showMatrixPage) {
  registerActivity(millis());
  if (showMatrixPage) changePage(MATRIX_PAGE);
}

// The UI is 30+ KB. Give it a content hash as an ETag so a normal reload
// revalidates with a tiny 304 instead of fetching the whole page. The hash
// changes by itself whenever the HTML source changes.
static const char* matrixUiEtag() {
  static char tag[12] = "";

  if (tag[0] == '\0') {
    uint32_t h = 2166136261u;
    size_t n = strlen_P(INDEX_HTML);

    for (size_t i = 0; i < n; i++) {
      h ^= pgm_read_byte(INDEX_HTML + i);
      h *= 16777619u;
    }

    snprintf(tag, sizeof(tag), "\"%08lx\"", (unsigned long)h);
  }

  return tag;
}

void handleRoot() {
  // When the setup AP is up but we have no internet, send the user to setup
  if (wifiApActive && WiFi.status() != WL_CONNECTED) {
    server.sendHeader("Location", "/wifi");
    server.send(302, "text/plain", "");
    return;
  }

  const char* tag = matrixUiEtag();

  server.sendHeader("Cache-Control", "no-cache");
  server.sendHeader("ETag", tag);

  if (server.header("If-None-Match") == tag) {
    server.send(304, "text/plain", "");
    return;
  }

  server.send_P(200, "text/html", INDEX_HTML);
}

void handleApiState() {
  // ?v=1 means the browser tab is actually on screen, so keep animations
  // running even if the OLED is showing a different page.
  if (server.hasArg("v")) webVisibleAt = millis();

  sendState();   // polled several times a second: does NOT count as activity
}

// The web preview and the canvas slots both expect the "canvas" layout:
// 16 bytes per row, bit 7 = leftmost pixel. Adafruit's own buffer is
// 128 bytes per page with bit 0 at the top, so it has to be re-packed.
static uint8_t oledMirror[FB_BYTES];

static const uint8_t* visibleFrameBuffer() {
  if (currentPage == MATRIX_PAGE && matrixReady) return frameBuf;

  const uint8_t* src = display.getBuffer();

  for (int y = 0; y < FB_H; y++) {
    const uint8_t* page = src + (y >> 3) * FB_W;
    uint8_t bit = 1 << (y & 7);
    uint8_t* dst = oledMirror + y * FB_ROW_BYTES;

    memset(dst, 0, FB_ROW_BYTES);

    for (int x = 0; x < FB_W; x++) {
      if (page[x] & bit) dst[x >> 3] |= 0x80 >> (x & 7);
    }
  }

  return oledMirror;
}

// The live copy of the OLED: 1024 raw bytes, 16 per row, bit 7 = left pixel
void handleApiFb() {
  server.sendHeader("Cache-Control", "no-store");
  server.setContentLength(FB_BYTES);
  server.send(200, "application/octet-stream", "");
  server.sendContent((const char*)visibleFrameBuffer(), FB_BYTES);
}

void handleApiSlot() {
  if (!server.hasArg("i")) {
    server.send(400, "text/plain", "bad slot");
    return;
  }

  int i = server.arg("i").toInt();

  if (i < 0 || i >= MATRIX_SLOTS) {
    server.send(400, "text/plain", "bad slot");
    return;
  }

  server.sendHeader("Cache-Control", "no-store");
  server.send_P(200, "application/octet-stream", (PGM_P)mxSlots[i], FB_BYTES);
}

// POST body: 2048 hex characters = the whole 128x64 picture
void handleApiDraw() {
  if (!server.hasArg("plain")) {
    server.send(400, "text/plain", "no body");
    return;
  }

  const String& body = server.arg("plain");

  if (!hexToBytes(body.c_str(), body.length(), frameBuf, FB_BYTES)) {
    server.send(400, "text/plain", "bad picture");
    return;
  }

  matrixMode = MX_DRAW;
  frameChanged();

  webActivity(true);
  sendState();
}

void handleApiMode() {
  String m = server.arg("m");

  if (m == "text") setMatrixMode(MX_TEXT);
  else if (m == "anim") setMatrixMode(MX_ANIM);
  else if (m == "draw") setMatrixMode(MX_DRAW);
  else {
    server.send(400, "text/plain", "bad mode");
    return;
  }

  webActivity(true);
  sendState();
}

void handleApiText() {
  bool restyle = false;

  if (server.hasArg("speed")) {
    textSpeedMs = constrain((int)server.arg("speed").toInt(), TEXT_SPEED_MIN, TEXT_SPEED_MAX);
    markSettingsDirty();
  }

  if (server.hasArg("size")) {
    textSizeSetting = constrain((int)server.arg("size").toInt(), TEXT_SIZE_MIN, TEXT_SIZE_MAX);
    restyle = true;
  }

  if (server.hasArg("scroll")) {
    textAlwaysScroll = server.arg("scroll").toInt() != 0;
    restyle = true;
  }

  if (restyle) {
    textScrollPos = 0;
    textNeedsRedraw = true;
    markSettingsDirty();
  }

  if (server.hasArg("t")) {
    setMatrixText(server.arg("t"));
    setMatrixMode(MX_TEXT);
    webActivity(true);
  } else {
    webActivity(false);
  }

  sendState();
}

void handleApiAnim() {
  bool changed = false;

  if (server.hasArg("id")) {
    int id = server.arg("id").toInt();

    if (id < 0 || id >= ANIM_COUNT) {
      server.send(400, "text/plain", "bad id");
      return;
    }

    currentAnim = (uint8_t)id;
    animSpeedMs = animDefaultMs[id];   // each animation starts at its own good speed
    changed = true;
  }

  if (server.hasArg("speed")) {
    animSpeedMs = constrain((int)server.arg("speed").toInt(), ANIM_SPEED_MIN, ANIM_SPEED_MAX);
    markSettingsDirty();
  }

  if (changed) setMatrixMode(MX_ANIM);

  webActivity(changed);
  sendState();
}

void handleApiBright() {
  if (!server.hasArg("v")) {
    server.send(400, "text/plain", "missing v");
    return;
  }

  int pct = constrain((int)server.arg("v").toInt(), 0, 100);
  userContrast = (uint8_t)((pct * 255) / 100);

  applyContrast();
  markSettingsDirty();

  webActivity(false);
  sendState();
}

void handleApiSave() {
  int i = server.arg("i").toInt();

  if (!server.hasArg("i") || i < 0 || i >= MATRIX_SLOTS) {
    server.send(400, "text/plain", "bad slot");
    return;
  }

  memcpy(mxSlots[i], visibleFrameBuffer(), FB_BYTES);   // saves whatever is on the screen right now

  if (!matrixSaveSlot(i)) {
    server.send(507, "text/plain", "flash full");
    return;
  }

  slotVersion++;

  webActivity(false);
  sendState();
}

void handleApiLoad() {
  int i = server.arg("i").toInt();

  if (!server.hasArg("i") || i < 0 || i >= MATRIX_SLOTS) {
    server.send(400, "text/plain", "bad slot");
    return;
  }

  memcpy(frameBuf, mxSlots[i], FB_BYTES);
  matrixMode = MX_DRAW;
  frameChanged();

  webActivity(true);
  sendState();
}

// ----- stopwatch / timer commands from the browser -----
void handleApiStopwatch() {
  String cmd = server.arg("cmd");
  unsigned long now = millis();

  if (cmd == "start") stopwatchStart(now);
  else if (cmd == "stop") stopwatchStop(now);
  else if (cmd == "toggle") stopwatchToggle(now);
  else if (cmd == "reset") stopwatchReset();
  else {
    server.send(400, "text/plain", "bad cmd");
    return;
  }

  registerActivity(now);
  changePage(STOPWATCH_PAGE);
  screenDirty = true;
  sendState();
}

void handleApiTimer() {
  String cmd = server.arg("cmd");
  unsigned long now = millis();

  if (server.hasArg("sec")) {
    timerSetDuration((unsigned long)constrain(server.arg("sec").toInt(), 0, 7200));
  }

  if (cmd == "start") timerStart(now);
  else if (cmd == "pause") timerPause(now);
  else if (cmd == "toggle") timerToggle(now);
  else if (cmd == "reset") timerReset();
  else if (cmd == "set") { /* duration only */ }
  else if (cmd.length() > 0) {
    server.send(400, "text/plain", "bad cmd");
    return;
  } else if (!server.hasArg("sec")) {
    server.send(400, "text/plain", "missing cmd");
    return;
  }

  registerActivity(now);
  changePage(TIMER_PAGE);
  screenDirty = true;
  sendState();
}

// ----- pomodoro / focus commands from the browser -----
void handleApiFocus() {
  String cmd = server.arg("cmd");
  unsigned long now = millis();

  if (server.hasArg("work")) {
    pomoSetTimes((unsigned long)constrain(server.arg("work").toInt(), 0, 7200), 0);
  }
  if (server.hasArg("brk")) {
    pomoSetTimes(0, (unsigned long)constrain(server.arg("brk").toInt(), 0, 3600));
  }

  if (cmd == "toggle") {
    pomoToggle(now);
  } else if (cmd == "reset") {
    pomoReset(now);
  } else if (cmd.length() > 0 && !server.hasArg("work") && !server.hasArg("brk")) {
    server.send(400, "text/plain", "bad cmd");
    return;
  }

  registerActivity(now);
  changePage(FOCUS_PAGE);
  screenDirty = true;
  sendState();
}

// ----- device settings (alarm, quiet hours, timezone, calendar, alerts) -----
void handleApiSettings() {
  char lblEsc[2 * sizeof(calEventLabel) + 4];
  char placeEsc[2 * sizeof(weatherPlace) + 4];
  char place[sizeof(weatherPlace)];

  float lat, lon;

  xSemaphoreTake(weatherMutex, portMAX_DELAY);
  strlcpy(place, weatherPlace, sizeof(place));
  lat = weatherLat;
  lon = weatherLon;
  xSemaphoreGive(weatherMutex);

  jsonEscape(calEventLabel, lblEsc, sizeof(lblEsc));
  jsonEscape(place, placeEsc, sizeof(placeEsc));

  char buf[1024];
  int n = snprintf(buf, sizeof(buf),
    "{\"alarms\":[");
  for (uint8_t i = 0; i < ALARM_SLOTS; i++) {
    const char* d = (alarms[i].days == ALARM_DAYS_ALL) ? "all"
                  : (alarms[i].days == ALARM_DAYS_WEEKDAYS) ? "wd" : "we";
    n += snprintf(buf + n, sizeof(buf) - n,
      "%s{\"h\":%u,\"m\":%u,\"d\":\"%s\",\"e\":%d}",
      i ? "," : "", (unsigned)alarms[i].hour, (unsigned)alarms[i].minute,
      d, alarms[i].enabled ? 1 : 0);
  }

  n += snprintf(buf + n, sizeof(buf) - n,
    "],\"quiet\":{\"on\":%d,\"s\":%u,\"e\":%u},\"tz\":[",
    quietHoursEnabled ? 1 : 0, (unsigned)quietStartHour, (unsigned)quietEndHour);

  for (uint8_t i = 0; i < TZ_COUNT; i++) {
    n += snprintf(buf + n, sizeof(buf) - n, "%s\"%s\"", i ? "," : "", TZ_TABLE[i].label);
  }

  snprintf(buf + n, sizeof(buf) - n,
    "],\"tzIdx\":%u,\"event\":{\"day\":%lu,\"label\":\"%s\"},"
    "\"night\":%d,\"rain\":%d,\"place\":\"%s\",\"lat\":%.4f,\"lon\":%.4f}",
    (unsigned)tzIndex, (unsigned long)calEventDay, lblEsc,
    nightAutoDim ? 1 : 0, rainAlertsEnabled ? 1 : 0,
    placeEsc, lat, lon);

  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", buf);
}

void handleApiAlarm() {
  if (!server.hasArg("i")) { server.send(400, "text/plain", "missing i"); return; }

  int i = server.arg("i").toInt();
  if (i < 0 || i >= ALARM_SLOTS) { server.send(400, "text/plain", "bad slot"); return; }

  if (server.hasArg("h")) alarms[i].hour = (uint8_t)constrain(server.arg("h").toInt(), 0, 23);
  if (server.hasArg("m")) alarms[i].minute = (uint8_t)constrain(server.arg("m").toInt(), 0, 59);
  if (server.hasArg("e")) alarms[i].enabled = (server.arg("e").toInt() != 0);

  if (server.hasArg("d")) {
    String d = server.arg("d");
    if (d == "all") alarms[i].days = ALARM_DAYS_ALL;
    else if (d == "wd") alarms[i].days = ALARM_DAYS_WEEKDAYS;
    else if (d == "we") alarms[i].days = ALARM_DAYS_WEEKENDS;
  }

  alarmSnoozeUntil = 0;
  focusSaveStats();
  screenDirty = true;
  server.send(200, "text/plain", "OK");
}

// Stops a ringing alarm from the web without changing its schedule.
void handleApiAlarmStop() {
  if (alarmRinging) alarmDismiss();
  server.send(200, "text/plain", "OK");
}

void handleApiQuiet() {
  if (server.hasArg("on")) quietHoursEnabled = (server.arg("on").toInt() != 0);
  if (server.hasArg("s")) quietStartHour = (uint8_t)constrain(server.arg("s").toInt(), 0, 23);
  if (server.hasArg("e")) quietEndHour = (uint8_t)constrain(server.arg("e").toInt(), 0, 23);

  focusSaveStats();
  server.send(200, "text/plain", "OK");
}

void handleApiTz() {
  int i = server.arg("i").toInt();
  if (i < 0 || i >= TZ_COUNT) { server.send(400, "text/plain", "bad tz"); return; }

  tzIndex = (uint8_t)i;
  applyTimezone();
  focusSaveStats();
  focusFlushNow();   // commit at once: a reset in the next 2 s must not revert the zone
  server.send(200, "text/plain", "OK");
}

void handleApiCalendar() {
  if (!server.hasArg("day")) { server.send(400, "text/plain", "missing day"); return; }

  calEventDay = (uint32_t)strtoul(server.arg("day").c_str(), nullptr, 10);

  if (calEventDay == 0) {
    calEventLabel[0] = '\0';
  } else if (server.hasArg("label")) {
    strlcpy(calEventLabel, server.arg("label").c_str(), sizeof(calEventLabel));
  }

  focusSaveStats();
  screenDirty = true;
  server.send(200, "text/plain", "OK");
}

void handleApiNight() {
  nightAutoDim = (server.arg("on").toInt() != 0);
  focusSaveStats();
  server.send(200, "text/plain", "OK");
}

void handleApiRain() {
  rainAlertsEnabled = (server.arg("on").toInt() != 0);
  focusSaveStats();
  server.send(200, "text/plain", "OK");
}

// Makes the device easy to spot: chime, eyes look up, screen wakes.
void handleApiFind() {
  unsigned long now = millis();

  registerActivity(now);
  buzzerAlert(BEEP_DOUBLE, sizeof(BEEP_DOUBLE) / sizeof(BEEP_DOUBLE[0]));
  requestExpression(SURPRISED_EYES);

  if (currentPage != EYES_PAGE) changePage(EYES_PAGE);

  server.send(200, "text/plain", "Here I am");
}

// ----- dashboard helpers: page switch, face picker, status, weather search -----
void handleApiPage() {
  if (!server.hasArg("i")) {
    server.send(400, "text/plain", "missing i");
    return;
  }

  int i = server.arg("i").toInt();

  if (i < 0 || i >= PAGE_COUNT) {
    server.send(400, "text/plain", "bad page");
    return;
  }

  registerActivity(millis());
  changePage((ScreenPage)i);
  screenDirty = true;
  sendState();
}

void handleApiExpression() {
  bool changed = false;

  if (server.hasArg("i")) {
    int i = server.arg("i").toInt();

    if (i < 0 || i >= EXPRESSION_COUNT) {
      server.send(400, "text/plain", "bad face");
      return;
    }

    // A manual pick switches the picker out of Auto so the chosen face stays.
    expressionAuto = false;
    lastManualExpressionChange = millis();
    weatherExpressionActive = false;
    markWeatherSuggestionConsumed();
    requestExpression((Expression)i);
    changed = true;
  }

  if (server.hasArg("auto")) {
    expressionAuto = (server.arg("auto").toInt() != 0);
    changed = true;
  }

  if (server.hasArg("int")) {
    expressionIntervalSec = constrain((int)server.arg("int").toInt(), 0, 120);
    changed = true;
  }

  if (!changed) {
    server.send(400, "text/plain", "missing face or auto");
    return;
  }

  lastFaceRequestAt = millis();
  focusSaveStats();
  screenDirty = true;
  sendState();
}

void handleApiStatus() {
  char placeEsc[2 * sizeof(weatherPlace) + 4];
  char ip[16];
  char buf[760];

  jsonEscape(weatherPlace, placeEsc, sizeof(placeEsc));

  IPAddress addr = WiFi.localIP();
  snprintf(ip, sizeof(ip), "%u.%u.%u.%u", addr[0], addr[1], addr[2], addr[3]);

  float lat, lon;
  xSemaphoreTake(weatherMutex, portMAX_DELAY);
  lat = weatherLat;
  lon = weatherLon;
  xSemaphoreGive(weatherMutex);

  const char* pageName = ((unsigned)currentPage < (unsigned)PAGE_COUNT)
                       ? pageNames[currentPage] : "?";

  Expression shownExpression = expressionChangePending ? pendingExpression : currentExpression;

  snprintf(buf, sizeof(buf),
    "{\"fw\":\"%s\",\"page\":%u,\"pageName\":\"%s\",\"ip\":\"%s\","
    "\"rssi\":%d,\"heap\":%u,\"minHeap\":%u,\"uptime\":%lu,"
    "\"chipC\":%.1f,\"reset\":\"%s\",\"expr\":%u,\"exprName\":\"%s\","
    "\"exprAuto\":%d,\"exprInt\":%u,\"place\":\"%s\",\"lat\":%.4f,\"lon\":%.4f}",
    FW_VERSION, (unsigned)currentPage, pageName, ip,
    (WiFi.status() == WL_CONNECTED) ? WiFi.RSSI() : 0,
    (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getMinFreeHeap(),
    (unsigned long)(millis() / 1000UL), temperatureRead(), resetReasonText(),
    (unsigned)shownExpression, expressionNames[shownExpression],
    expressionAuto ? 1 : 0, (unsigned)expressionIntervalSec,
    placeEsc, lat, lon);

  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", buf);
}

// Called from the web studio. Geocoding is a short synchronous request on
// the web thread; the new location is stored and the weather task is woken.
void handleApiWeather() {
  if (server.hasArg("refresh")) {
    nextWeatherAttempt = millis();
    screenDirty = true;
    server.send(200, "application/json", "{\"ok\":true,\"action\":\"refresh\"}");
    return;
  }

  if (!server.hasArg("city")) {
    server.send(400, "application/json", "{\"ok\":false,\"error\":\"missing city\"}");
    return;
  }

  char name[32] = "";
  char country[32] = "";
  char err[40] = "";
  float lat = 0, lon = 0;

  if (!geocodeCity(server.arg("city").c_str(), name, sizeof(name), lat, lon,
                   country, sizeof(country), err, sizeof(err))) {
    char out[96];
    char errEsc[2 * sizeof(err) + 4];
    jsonEscape(err, errEsc, sizeof(errEsc));
    snprintf(out, sizeof(out), "{\"ok\":false,\"error\":\"%s\"}", errEsc);
    server.send(200, "application/json", out);
    return;
  }

  xSemaphoreTake(weatherMutex, portMAX_DELAY);
  weatherLat = lat;
  weatherLon = lon;
  strlcpy(weatherPlace, name, sizeof(weatherPlace));
  xSemaphoreGive(weatherMutex);

  focusSaveStats();
  focusFlushNow();

  nextWeatherAttempt = millis();
  screenDirty = true;

  char nameEsc[2 * sizeof(name) + 4];
  char countryEsc[2 * sizeof(country) + 4];
  jsonEscape(name, nameEsc, sizeof(nameEsc));
  jsonEscape(country, countryEsc, sizeof(countryEsc));

  char out[180];
  snprintf(out, sizeof(out),
    "{\"ok\":true,\"name\":\"%s\",\"country\":\"%s\",\"lat\":%.4f,\"lon\":%.4f}",
    nameEsc, countryEsc, lat, lon);

  server.send(200, "application/json", out);
}

// Sensitive routes (restart, OTA, Wi-Fi changes) need HTTP Basic auth:
// username "admin", password WEB_PASS (defined in the main sketch).
static bool requireAuth() {
  if (server.authenticate("admin", WEB_PASS)) return true;
  server.requestAuthentication();
  return false;
}

void handleApiRestart() {
  if (!requireAuth()) return;
  focusFlushNow();
  server.send(200, "text/plain", "Restarting...");
  delay(350);
  ESP.restart();
}

// ----- OTA firmware upload (needs an OTA-capable partition scheme) -----
static bool otaAuthed = false;

void handleOtaUpload() {
  HTTPUpload& up = server.upload();

  if (up.status == UPLOAD_FILE_START) {
    otaAuthed = server.authenticate("admin", WEB_PASS);
    if (!otaAuthed) return;   // discard the stream; handleOtaDone sends the 401
    focusFlushNow();                 // persist settings before touching flash

    if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {
      Update.printError(Serial);
    }
  } else if (up.status == UPLOAD_FILE_WRITE) {
    if (!otaAuthed) return;
    if (Update.write(up.buf, up.currentSize) != up.currentSize) {
      Update.printError(Serial);
    }
  } else if (up.status == UPLOAD_FILE_END) {
    if (!otaAuthed) return;
    if (!Update.end(true)) Update.printError(Serial);
  } else if (up.status == UPLOAD_FILE_ABORTED) {
    if (otaAuthed) Update.abort();
  }
}

void handleOtaDone() {
  if (!requireAuth()) return;

  if (Update.hasError()) {
    server.send(200, "text/plain", "Update failed. Check the Serial log.");
    return;
  }

  server.send(200, "text/plain", "Update OK. Rebooting...");
  delay(600);
  ESP.restart();
}

// =====================================================
// WIFI SETUP PORTAL  (http://192.168.4.1/wifi)
// =====================================================

const char WIFI_HTML[] PROGMEM = R"wifihtml(<!doctype html><html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Cute Desk Assistant WiFi</title>
<style>
body{font-family:system-ui,sans-serif;background:#0f1115;color:#e8e8e8;margin:0;padding:18px}
h2{margin:0 0 6px;font-size:20px}
p{color:#9aa4b2;font-size:14px;line-height:1.4}
select,input,button{box-sizing:border-box;width:100%;padding:12px;margin:6px 0;font-size:16px;border-radius:10px;border:1px solid #2a2f3a;background:#171a21;color:#e8e8e8}
button{background:#2ecc71;color:#06210f;font-weight:700;border:0}
button.danger{background:#e74c3c;color:#fff;font-weight:600}
#saved button{background:#3498db;color:#fff;font-weight:600;margin:4px 6px 4px 0;width:auto;padding:8px 12px;font-size:14px}
#saved button.rm{background:#e74c3c}
small{color:#9aa4b2}
</style></head><body>
<h2>Cute Desk Assistant</h2>
<p>Pick a network, enter its password and press Save. The device restarts and joins it; if it cannot, it moves on to the next saved network. The portal switches itself off 5 minutes after the device is connected.</p>
<select id="net"><option value="">Scanning...</option></select>
<input id="ssid" placeholder="or type the SSID" autocomplete="off" autocapitalize="none">
<input id="pass" type="password" placeholder="password">
<button id="save">Save &amp; restart</button>
<p id="msg"></p>
<p><small>Saved networks: <span id="known">-</span></small></p>
<div id="saved"></div>
<button class="danger" id="forget">Forget all saved networks</button>
<script>
const $=s=>document.querySelector(s);
async function scan(){
  try{
    const r=await fetch('/api/wifi/scan',{cache:'no-store'});
    const j=await r.json();
    $('#known').textContent=j.known.length?j.known.join(', '):'none';
    const saved=$('#saved');saved.innerHTML='';
    j.known.forEach((s,i)=>{
      const b=document.createElement('button');
      b.textContent='Connect now: '+s;
      b.onclick=async()=>{
        $('#msg').textContent='Restarting to join '+s+'...';
        try{await fetch('/api/wifi/connect',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:'i='+i,cache:'no-store'})}catch(e){}
      };
      saved.appendChild(b);
      const rm=document.createElement('button');
      rm.className='rm';rm.textContent='Remove';
      rm.onclick=async()=>{
        if(!confirm('Remove '+s+' from saved networks?'))return;
        try{const r=await fetch('/api/wifi/del',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:'i='+i,cache:'no-store'});$('#msg').textContent=await r.text();scan()}catch(e){}
      };
      saved.appendChild(rm);
    });
    const sel=$('#net');sel.innerHTML='<option value="">- scanned networks -</option>';
    j.nets.forEach(n=>{const o=document.createElement('option');o.value=n.s;o.textContent=n.s+' ('+n.r+' dBm, ch '+n.c+')';sel.appendChild(o)});
  }catch(e){$('#msg').textContent='Scan failed: '+e}
}
$('#net').onchange=e=>{if(e.target.value)$('#ssid').value=e.target.value};
$('#save').onclick=async()=>{
  const ssid=($('#ssid').value||$('#net').value).trim();
  const pass=$('#pass').value;
  if(!ssid){$('#msg').textContent='Pick or type a network name.';return}
  $('#msg').textContent='Saving...';
  try{
    const r=await fetch('/api/wifi/save',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:'ssid='+encodeURIComponent(ssid)+'&pass='+encodeURIComponent(pass),cache:'no-store'});
    $('#msg').textContent=await r.text();
  }catch(e){$('#msg').textContent='Save failed: '+e}
};
$('#forget').onclick=async()=>{
  if(!confirm('Delete all saved WiFi networks?'))return;
  $('#msg').textContent='Forgetting...';
  try{const r=await fetch('/api/wifi/forget',{method:'POST',cache:'no-store'});$('#msg').textContent=await r.text()}catch(e){$('#msg').textContent='Failed: '+e}
};
scan();
</script></body></html>)wifihtml";

void handleWifiPage() {
  server.sendHeader("Cache-Control", "no-store");
  server.send_P(200, "text/html", WIFI_HTML);
}

void handleApiWifiScan() {
  int n = WiFi.scanNetworks();
  if (n < 0) n = 0;

  String out = "{\"known\":[";
  for (uint8_t i = 0; i < wifiNetCount; i++) {
    if (i) out += ',';
    char esc[80];
    jsonEscape(wifiNets[i].ssid, esc, sizeof(esc));
    out += '"'; out += esc; out += '"';
  }

  out += "],\"nets\":[";
  for (int i = 0; i < n; i++) {
    if (i) out += ',';
    char esc[80];
    jsonEscape(WiFi.SSID(i).c_str(), esc, sizeof(esc));
    out += "{\"s\":\""; out += esc; out += "\",\"r\":";
    out += (int)WiFi.RSSI(i);
    out += ",\"c\":";
    out += (int)WiFi.channel(i);
    out += ",\"e\":";
    out += (int)WiFi.encryptionType(i);
    out += '}';
  }
  out += "],\"try\":";
  out += (int)wifiLastAttempt;
  out += ",\"status\":";
  out += (int)WiFi.status();
  out += ",\"reason\":";
  out += (int)wifiLastReason;
  out += "}";

  WiFi.scanDelete();

  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", out);
}

void handleApiWifiConnect() {
  if (!requireAuth()) return;
  int i = server.arg("i").toInt();
  if (i < 0 || i >= wifiNetCount) {
    server.send(400, "application/json", "{\"ok\":0}");
    return;
  }

  char esc[80];
  jsonEscape(wifiNets[i].ssid, esc, sizeof(esc));

  char out[128];
  snprintf(out, sizeof(out), "{\"ok\":1,\"i\":%d,\"ssid\":\"%s\",\"restart\":1}", i, esc);

  wifiMoveNetToFront((uint8_t)i);
  focusFlushNow();

  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", out);
  server.client().flush();

  delay(400);
  ESP.restart();   // clean radio: the boot path joins it first
}

void handleApiWifiDelete() {
  if (!requireAuth()) return;
  int i = server.arg("i").toInt();
  if (i < 0 || i >= wifiNetCount) {
    server.send(400, "text/plain", "bad index");
    return;
  }

  for (uint8_t j = (uint8_t)i; j + 1 < wifiNetCount; j++) wifiNets[j] = wifiNets[j + 1];
  wifiNetCount--;
  memset(&wifiNets[wifiNetCount], 0, sizeof(WifiNet));

  if (wifiLastGood == (int8_t)i) wifiLastGood = -1;
  else if (wifiLastGood > (int8_t)i) wifiLastGood--;

  wifiSaveNets();
  server.send(200, "text/plain", "Removed");
}

void handleApiWifiSave() {
  if (!requireAuth()) return;
  if (!server.hasArg("ssid") || server.arg("ssid").length() == 0) {
    server.send(400, "text/plain", "missing ssid");
    return;
  }

  String ssidArg = server.arg("ssid");
  wifiAddNet(ssidArg.c_str(), server.arg("pass").c_str());

  char esc[80];
  jsonEscape(ssidArg.c_str(), esc, sizeof(esc));

  char msg[128];
  snprintf(msg, sizeof(msg), "Saved. Restarting to join %s...", esc);

  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "text/plain", msg);
  server.client().flush();

  focusFlushNow();

  delay(400);
  ESP.restart();   // boot with the saved network first: a clean join, and
                   // the boot list falls through to the others if it fails
}

void handleApiWifiForget() {
  if (!requireAuth()) return;
  wifiClearNets();

  server.send(200, "text/plain", "Forgotten. Restarting...");
  focusFlushNow();
  delay(600);
  ESP.restart();
}

void handleNotFound() {
  // Captive portal: anything that is not an API call goes to the setup page
  if (wifiApActive && !server.uri().startsWith("/api/")) {
    server.sendHeader("Location", "/wifi");
    server.send(302, "text/plain", "");
    return;
  }

  server.send(404, "text/plain", "not found");
}

void startWebServer() {
  if (webStarted) return;

  server.on("/", HTTP_GET, handleRoot);
  server.on("/api/state", HTTP_GET, handleApiState);
  server.on("/api/fb", HTTP_GET, handleApiFb);
  server.on("/api/slot", HTTP_GET, handleApiSlot);
  server.on("/api/draw", HTTP_POST, handleApiDraw);
  server.on("/api/mode", HTTP_GET, handleApiMode);
  server.on("/api/text", HTTP_GET, handleApiText);
  server.on("/api/anim", HTTP_GET, handleApiAnim);
  server.on("/api/bright", HTTP_GET, handleApiBright);
  server.on("/api/save", HTTP_GET, handleApiSave);
  server.on("/api/load", HTTP_GET, handleApiLoad);
  server.on("/api/stopwatch", HTTP_GET, handleApiStopwatch);
  server.on("/api/timer", HTTP_GET, handleApiTimer);
  server.on("/api/focus", HTTP_GET, handleApiFocus);
  server.on("/api/settings", HTTP_GET, handleApiSettings);
  server.on("/api/alarm", HTTP_GET, handleApiAlarm);
  server.on("/api/alarmstop", HTTP_GET, handleApiAlarmStop);
  server.on("/api/quiet", HTTP_GET, handleApiQuiet);
  server.on("/api/tz", HTTP_GET, handleApiTz);
  server.on("/api/calendar", HTTP_GET, handleApiCalendar);
  server.on("/api/night", HTTP_GET, handleApiNight);
  server.on("/api/rain", HTTP_GET, handleApiRain);
  server.on("/api/find", HTTP_GET, handleApiFind);
  server.on("/api/page", HTTP_GET, handleApiPage);
  server.on("/api/expression", HTTP_GET, handleApiExpression);
  server.on("/api/status", HTTP_GET, handleApiStatus);
  server.on("/api/weather", HTTP_GET, handleApiWeather);
  server.on("/api/restart", HTTP_POST, handleApiRestart);
  server.on("/api/ota", HTTP_POST, handleOtaDone, handleOtaUpload);
  server.on("/wifi", HTTP_GET, handleWifiPage);
  server.on("/api/wifi/scan", HTTP_GET, handleApiWifiScan);
  server.on("/api/wifi/connect", HTTP_POST, handleApiWifiConnect);
  server.on("/api/wifi/del", HTTP_POST, handleApiWifiDelete);
  server.on("/api/wifi/save", HTTP_POST, handleApiWifiSave);
  server.on("/api/wifi/forget", HTTP_POST, handleApiWifiForget);
  server.onNotFound(handleNotFound);

  // The ESP32 core never notices a peer FIN (recv()==0 is treated as "still
  // connected"), so its WebServer would hold each finished connection for the
  // full close-wait and the next request waits seconds. Close it ourselves as
  // soon as the route handler has written the response.
  server.addMiddleware([](WebServer &srv, Middleware::Callback next) {
    bool ok = next();
    srv.client().stop();
    return ok;
  });

  server.begin();

  // Lets you open http://esp32-matrix.local/ instead of typing the IP
  // (works on most phones/PCs; the IP is also shown on the Wi-Fi page).
  if (MDNS.begin("esp32-matrix")) {
    MDNS.addService("http", "tcp", 80);
  }

  webStarted = true;

  Serial.print("Canvas UI ready: http://");
  Serial.print(WiFi.status() == WL_CONNECTED ? WiFi.localIP() : WiFi.softAPIP());
  Serial.println("/  (WiFi setup: /wifi)");
}

// =====================================================
// ENTRY POINTS CALLED FROM THE MAIN SKETCH
// =====================================================

void matrixInit() {
  frameBuf = frameCv.getBuffer();

  if (!frameBuf) {
    Serial.println("Canvas: out of memory, CANVAS page disabled");
    return;
  }

  matrixLoadSettings();
  applyContrast();

  memcpy(frameBuf, mxSlots[0], FB_BYTES);   // start on the first saved picture
  matrixReady = true;
  matrixDirty = true;
}

void matrixLoop(unsigned long now) {
  if (!matrixReady) return;

  // Start the web server as soon as WiFi is up, or when the setup AP is on
  if (!webStarted) {
    wifi_mode_t m = WiFi.getMode();
    bool apOn = (m == WIFI_MODE_AP || m == WIFI_MODE_APSTA);
    if (WiFi.status() == WL_CONNECTED || apOn) startWebServer();
  }

  if (webStarted) server.handleClient();

  // Captive portal: answer DNS lookups while the setup AP is on
  if (dnsStarted) dnsServer.processNextRequest();

  updateMatrixEngine(now);

  // Write settings to flash 3 s after the last change (not on every slider tick)
  if (settingsDirty && elapsed(now, settingsDirtyAt) > 3000) matrixSaveSettings();
}
