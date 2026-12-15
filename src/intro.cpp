#include "intro.h"
#include "font_cute.h"
#include "sound.h"

namespace {
constexpr int LINE_H = 19;
constexpr uint32_t CHAR_MS = 70;
constexpr uint32_t LINE_GAP_MS = 150;

const Note BLIP[] = {{2600, 18}};
bool (*skipFn)() = nullptr;
bool skipped = false;

uint32_t decodeUtf8(const char*& s) {
  uint8_t c = *s++;
  if (c < 0x80) return c;
  int extra = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : 1;
  uint32_t cp = c & (0x3F >> extra);
  while (extra-- && (*s & 0xC0) == 0x80) cp = (cp << 6) | (*s++ & 0x3F);
  return cp;
}

int findGlyph(uint32_t cp) {
  int lo = 0, hi = CUTE_FONT_COUNT - 1;
  while (lo <= hi) {
    int mid = (lo + hi) / 2;
    if (CUTE_FONT_CODES[mid] == cp) return mid;
    if (CUTE_FONT_CODES[mid] < cp) lo = mid + 1; else hi = mid - 1;
  }
  return -1;
}

int textWidth(const char* s) {
  int w = 0;
  while (*s) {
    int g = findGlyph(decodeUtf8(s));
    w += g >= 0 ? CUTE_FONT_ADV[g] : CUTE_FONT_HEIGHT / 2;
  }
  return w;
}

void drawText(Adafruit_SSD1306& d, int x, int y, const char* s, int maxChars) {
  for (int count = 0; *s && count < maxChars; ++count) {
    int g = findGlyph(decodeUtf8(s));
    if (g < 0) {
      x += CUTE_FONT_HEIGHT / 2;
      continue;
    }
    const uint8_t* bits = &CUTE_FONT_BITS[g * CUTE_FONT_HEIGHT * CUTE_FONT_BPR];
    for (int row = 0; row < CUTE_FONT_HEIGHT; ++row) {
      for (int col = 0; col < CUTE_FONT_BPR * 8; ++col) {
        if (bits[row * CUTE_FONT_BPR + col / 8] & (0x80 >> (col % 8))) d.drawPixel(x + col, y + row, SSD1306_WHITE);
      }
    }
    x += CUTE_FONT_ADV[g];
  }
}

int charCount(const char* s) {
  int n = 0;
  while (*s) {
    decodeUtf8(s);
    ++n;
  }
  return n;
}

bool isSpaceAt(const char* s, int index) {
  for (int i = 0; i < index && *s; ++i) decodeUtf8(s);
  return *s == ' ';
}

void wait(uint32_t ms) {
  uint32_t start = millis();
  while (!skipped && millis() - start < ms) {
    Sound::update(millis());
    if (skipFn && skipFn()) skipped = true;
    delay(2);
  }
}

void drawPage(Adafruit_SSD1306& d, const IntroPage& p, int line, int chars) {
  int n = 0;
  while (n < 3 && p.lines[n]) ++n;
  int top = (d.height() - n * LINE_H) / 2 + 1;

  d.clearDisplay();
  for (int i = 0; i <= line && i < n; ++i) {
    const char* s = p.lines[i];
    int x = (d.width() - textWidth(s)) / 2;
    drawText(d, x, top + i * LINE_H, s, i < line ? INT16_MAX : chars);
  }
  d.display();
}
}

bool playIntro(Adafruit_SSD1306& d, const IntroPage* pages, size_t count, bool (*skip)()) {
  skipFn = skip;
  skipped = false;

  for (size_t pi = 0; pi < count && !skipped; ++pi) {
    const IntroPage& p = pages[pi];
    for (int li = 0; li < 3 && p.lines[li] && !skipped; ++li) {
      int total = charCount(p.lines[li]);
      for (int c = 1; c <= total && !skipped; ++c) {
        drawPage(d, p, li, c);
        if (!isSpaceAt(p.lines[li], c - 1)) Sound::play(MELODY(BLIP), random(90, 116) / 100.0f);
        wait(CHAR_MS);
      }
      wait(LINE_GAP_MS);
    }
    wait(p.holdMs);
  }

  Sound::stop();
  d.clearDisplay();
  d.display();
  return skipped;
}
