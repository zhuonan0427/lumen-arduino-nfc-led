#include "emulatetag.h"
#include "NdefMessage.h"
#include <Adafruit_NeoPixel.h>
#include <math.h>

// ================= LED CONFIG =================
#define LED_PIN   6
#define WIDTH     8
#define HEIGHT    8
#define NUM_LEDS  (WIDTH * HEIGHT)

Adafruit_NeoPixel strip(NUM_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);

// ================= PN532 SPI =================
#define NFC_INTERFACE_SPI
#include <SPI.h>
#include <PN532_SPI.h>
#include <PN532_SPI.cpp>
#include "PN532.h"

PN532_SPI pn532spi(SPI, 10);
EmulateTag nfc(pn532spi);

uint8_t uid[3] = {0x12, 0x34, 0x56};
uint8_t ndefBuf[120];
int ndefSize;

// ================= MODES =================
enum Mode { CODE, IMAGE, AUDIO, TEXT };
Mode mode = CODE;

// ================= URL MAP =================
const char* NODE_URLS[] = {
  "https://reurl.cc/W8zMvx",
  "https://reurl.cc/W8zMvx",
  "https://reurl.cc/W8zMvx",
  "https://reurl.cc/W8zMvx"
};

// ================= PALETTE =================
const uint32_t C_DEEP  = 0x054CD6;
const uint32_t C_LIGHT = 0xCDEFFF;
const uint32_t C_L2    = 0xA9D2FE;
const uint32_t C_D2    = 0x3879E5;
const uint32_t C_PURP  = 0x8F8BF2;
const uint32_t C_YELL  = 0xFFFDE0;
const uint32_t C_GREEN = 0xCAE1C9;

const uint32_t P_BLUE  = 0x004BFF;
const uint32_t P_PURP  = 0x6A4DFF;
const uint32_t P_GREEN = 0x30FFB0;
const uint32_t P_YELL  = 0xFFE83A;

// ================= UTIL FUNCTIONS =================
int xyToIndex(int x, int y) {
  if (y % 2 == 0) return y * WIDTH + x;
  return y * WIDTH + (WIDTH - 1 - x);
}

uint32_t rgb(uint8_t r, uint8_t g, uint8_t b) {
  return strip.Color(r, g, b);
}

uint32_t blend(uint32_t a, uint32_t b, float t) {
  uint8_t ar = (a >> 16) & 0xFF, ag = (a >> 8) & 0xFF, ab = a & 0xFF;
  uint8_t br = (b >> 16) & 0xFF, bg = (b >> 8) & 0xFF, bb = b & 0xFF;
  uint8_t r  = ar + (br - ar) * t;
  uint8_t g  = ag + (bg - ag) * t;
  uint8_t bl = ab + (bb - ab) * t;
  return rgb(r, g, bl);
}

uint32_t hexRGB(uint32_t hex) {
  return rgb((hex >> 16) & 0xFF, (hex >> 8) & 0xFF, hex & 0xFF);
}

uint32_t scaleColor(uint32_t c, float s) {
  uint8_t r = (c >> 16) & 0xFF;
  uint8_t g = (c >> 8)  & 0xFF;
  uint8_t b =  c        & 0xFF;
  return rgb((uint8_t)(r * s), (uint8_t)(g * s), (uint8_t)(b * s));
}

void setXY(int x, int y, uint32_t c) {
  if (x < 0 || x >= WIDTH || y < 0 || y >= HEIGHT) return;
  strip.setPixelColor(xyToIndex(x, y), c);
}

void clearAll() { strip.clear(); }

// ================= NFC / URL =================
void updateNDEFByMode() {
  NdefMessage message;
  switch (mode) {
    case CODE:  message.addUriRecord(NODE_URLS[0]); break;
    case IMAGE: message.addUriRecord(NODE_URLS[1]); break;
    case AUDIO: message.addUriRecord(NODE_URLS[2]); break;
    case TEXT:  message.addUriRecord(NODE_URLS[3]); break;
  }

  ndefSize = message.getEncodedSize();
  if (ndefSize > (int)sizeof(ndefBuf)) {
    Serial.println("NDEF buffer too small");
    while (1);
  }

  message.encode(ndefBuf);
  nfc.setNdefFile(ndefBuf, ndefSize);
  Serial.print("NDEF updated → ");
  Serial.println(NODE_URLS[(int)mode]);
}

// ================= VISUALS =================
void drawCODE(uint32_t tick) {
  uint32_t baseDark = rgb(6, 38, 184);
  uint32_t baseMid  = rgb(30, 102, 255);
  uint32_t accent   = rgb(61, 255, 255);
  uint32_t cursorC  = rgb(255, 253, 224);

  uint8_t scanY = (tick / 280) % HEIGHT;
  bool cursorOn = ((tick / 250) % 2) == 0;

  strip.clear();
  for (int y = 0; y < HEIGHT; y++) {
    for (int x = 0; x < WIDTH; x++) {
      bool checker = ((x + y) % 2 == 0);
      bool grid    = (x % 2 == 0) || (y % 2 == 0);
      int dx = (x <= 3) ? x : (7 - x);
      int dy = (y <= 3) ? y : (7 - y);
      int brightness = 25 + (checker ? 12 : 0) + (grid ? 18 : 0) + (dx + dy) * 10;
      float t = min(1.0, brightness / 160.0);
      uint32_t col = blend(baseDark, baseMid, t);

      if (y == scanY) col = blend(col, accent, 0.7);
      else if ((y + 1) % HEIGHT == scanY) col = blend(col, accent, 0.25);
      if ((x == 1 || x == 3 || x == 5) && (y % 3 != 0)) col = blend(col, accent, 0.18);
      setXY(x, y, col);
    }
  }

  if (cursorOn) {
    setXY(6, (scanY + 1) % HEIGHT, cursorC);
    setXY(5, (scanY + 1) % HEIGHT, blend(cursorC, accent, 0.3));
  }
}

void drawIMAGE(uint32_t ms) {
  uint32_t C1 = rgb(5,  76, 214);
  uint32_t C2 = rgb(56, 121, 229);
  uint32_t C3 = rgb(169,210,254);
  uint32_t C4 = rgb(205,239,255);
  uint32_t C5 = rgb(143,139,242);
  uint32_t C6 = rgb(255,253,224);
  uint32_t C7 = rgb(202,225,201);

  uint16_t t  = (uint16_t)(ms / 180);
  uint16_t t2 = (uint16_t)(ms / 420);

  strip.clear();
  for (int y = 0; y < HEIGHT; y++) {
    for (int x = 0; x < WIDTH; x++) {
      uint8_t n1 = (uint8_t)((x * 31 + y * 57 + t) & 255);
      uint8_t n2 = (uint8_t)((x * 17 + y * 91 + t2) & 255);
      float v = (n1 / 255.0f) * 0.65f + (n2 / 255.0f) * 0.35f;

      uint32_t a, b; float k;
      if (v < 0.18f) { a=C1; b=C2; k=v/0.18f; }
      else if (v < 0.36f) { a=C2; b=C3; k=(v-0.18f)/0.18f; }
      else if (v < 0.52f) { a=C3; b=C4; k=(v-0.36f)/0.16f; }
      else if (v < 0.68f) { a=C4; b=C5; k=(v-0.52f)/0.16f; }
      else if (v < 0.84f) { a=C5; b=C7; k=(v-0.68f)/0.16f; }
      else { a=C7; b=C6; k=(v-0.84f)/0.16f; }

      uint32_t col = blend(a, b, k);
      uint8_t breathe = (uint8_t)((ms / 40 + x * 13 + y * 7) & 255);
      float breatheK = 0.70f + (breathe / 255.0f) * 0.20f;
      col = blend(rgb(0,0,0), col, breatheK);
      setXY(x, y, col);
    }
  }
}

void drawAUDIO(uint32_t t) {
  clearAll();
  float amp = 0.5f + 0.5f * sin(t * 0.0024f) * (0.65f + 0.35f * sin(t * 0.0011f));
  int h = (int)(amp * 7);
  uint32_t low = scaleColor(hexRGB(C_D2), 0.35f);
  uint32_t mid = scaleColor(hexRGB(P_BLUE), 0.65f);
  uint32_t hi  = scaleColor(hexRGB(P_GREEN), 0.55f);

  for (int x = 0; x < WIDTH; x++) {
    int dist = abs(x - 3);
    int localH = max(0, h - dist);
    for (int y = 0; y < HEIGHT; y++) {
      if (y >= HEIGHT - localH - 1) {
        float k = (float)(y - (HEIGHT - localH - 1)) / max(1, localH);
        uint32_t c = blend(mid, hi, k);
        setXY(x, y, c);
      } else setXY(x, y, low);
    }
  }

  if ((t / 420) % 4 == 0) {
    setXY((t / 110) % WIDTH, 0, scaleColor(hexRGB(P_YELL), 0.45f));
  }

void drawTEXT(uint32_t t) {
  clearAll();

  uint32_t base = scaleColor(hexRGB(C_D2), 0.30f);
  for (int y = 0; y < HEIGHT; y++)
    for (int x = 0; x < WIDTH; x++)
      setXY(x, y, base);

  int row = (t / 180) % HEIGHT;
  bool linger = ((t / 900) % 4 == 0);
  for (int x = 0; x < WIDTH; x++) {
    float k = linger ? 0.9f : 0.7f;
    setXY(x, row, scaleColor(hexRGB(P_BLUE), k));
  }

  // emphasis line
  if (row % 3 == 0) {
    for (int x = 0; x < WIDTH; x++) {
      setXY(x, row, scaleColor(hexRGB(C_LIGHT), 0.55f));
    }
  }

  for (int y = 0; y < HEIGHT; y++) {
    setXY(2, y, scaleColor(hexRGB(C_LIGHT), 0.40f));
    setXY(5, y, scaleColor(hexRGB(C_LIGHT), 0.40f));
  }

  uint16_t phase = (t / 200) % 30;
  if (phase < 18) {
    float fade = (phase < 6) ? (phase / 6.0f) : (phase > 12 ? (18 - phase) / 6.0f : 1.0f);
    int x = 1 + (t / 400) % 6;
    int y = 1 + (t / 520) % 6;
    setXY(x, y, scaleColor(hexRGB(P_PURP), 0.45f * fade));
  }
}

// ================= SETUP =================
void setup() {
  Serial.begin(115200);
  while (!Serial);

  strip.begin();
  strip.setBrightness(180);
  strip.show();

  nfc.setUid(uid);
  updateNDEFByMode();
  nfc.init();

  Serial.println("NFC Tag + LED ready (Android only)");
}

// ================= LOOP =================
void loop() {
  static uint32_t lastTapMs = 0;
  uint32_t now = millis();

  // ===== NFC emulate with timeout (non-blocking) =====
  bool tapped = nfc.emulate(40);   // 40ms window

  if (tapped && (now - lastTapMs > 100)) {
    lastTapMs = now;

    // NFC TAP = switch mode
    mode = (Mode)((mode + 1) % 4);
    updateNDEFByMode();

    Serial.print("📱 NFC TAP → MODE = ");
    Serial.println((int)mode);
  }

  // ===== LED render (always running) =====
  switch (mode) {
    case CODE:  drawCODE(now);  break;
    case IMAGE: drawIMAGE(now); break;
    case AUDIO: drawAUDIO(now); break;
    case TEXT:  drawTEXT(now);  break;
  }
  strip.show();
}