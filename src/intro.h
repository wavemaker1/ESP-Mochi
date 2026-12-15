#pragma once
#include <Adafruit_SSD1306.h>

struct IntroPage {
  const char* lines[3];
  uint16_t holdMs;
};

// skip이 true를 돌려주면 즉시 끝낸다. 건너뛰었으면 true를 반환한다.
bool playIntro(Adafruit_SSD1306& d, const IntroPage* pages, size_t count, bool (*skip)());
