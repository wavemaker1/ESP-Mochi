#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "face.h"
#include "sound.h"
#include "voice.h"
#include "intro.h"

constexpr uint8_t TOUCH_PIN = 1;
constexpr uint8_t BUZZER_PIN = 0;
constexpr uint8_t I2C_SDA = 2;
constexpr uint8_t I2C_SCL = 3;
constexpr uint8_t SCREEN_W = 128;
constexpr uint8_t SCREEN_H = 64;
constexpr uint8_t VOLUME_PERCENT = 20;

constexpr uint32_t DEBOUNCE_MS = 25;
constexpr uint32_t LONG_PRESS_MS = 800;
constexpr uint32_t DOUBLE_TAP_GAP_MS = 300;
constexpr uint8_t ANNOY_TAPS = 5;
constexpr uint32_t ANNOY_WINDOW_MS = 3000;
constexpr uint32_t DIZZY_WINDOW_MS = 10000;
constexpr uint32_t BORED_AFTER_MS = 45000;
constexpr uint32_t SLEEPY_AFTER_MS = 90000;
constexpr uint32_t SLEEP_AFTER_MS = 150000;
constexpr uint32_t PURR_INTERVAL_MS = 2500;

const IntroPage INTRO[] = {
  {{"반가워!", nullptr, nullptr}, 900},
  {{"나는", "다사이 모찌야", nullptr}, 1300},
  {{"잘 부탁해♥", nullptr, nullptr}, 900},
};

Adafruit_SSD1306 display(SCREEN_W, SCREEN_H, &Wire, -1);
Face face(display);

enum class Base { Awake, Bored, Sleepy, Asleep };
Base base = Base::Awake;
uint32_t lastInteraction = 0;

struct Step { ExprId e; uint16_t ms; };
Step steps[3];
uint8_t stepLen = 0, stepPos = 0;
bool stepSound = true;
uint32_t stepUntil = 0;
bool holding = false;
uint32_t nextIdleAct = 0, nextPurr = 0, lastAngry = 0;
ExprId lastTapExpr = NEUTRAL;

ExprId baseExpr() {
  switch (base) {
    case Base::Bored: return BORED;
    case Base::Sleepy: return SLEEPY;
    case Base::Asleep: return SLEEP;
    default: return NEUTRAL;
  }
}

void show(ExprId e, bool withSound = true) {
  face.setExpression(e);
  if (withSound) Voice::play(e);
  Serial.printf("expr: %s\n", Face::name(e));
}

bool reacting() { return stepPos < stepLen; }

void react(std::initializer_list<Step> list, uint32_t now, bool withSound = true) {
  stepLen = 0;
  for (const Step& s : list) if (stepLen < 3) steps[stepLen++] = s;
  stepPos = 0;
  stepSound = withSound;
  show(steps[0].e, withSound);
  stepUntil = now + steps[0].ms;
}

void updateReaction(uint32_t now) {
  if (!reacting() || holding || now < stepUntil) return;
  if (++stepPos < stepLen) {
    show(steps[stepPos].e, stepSound);
    stepUntil = now + steps[stepPos].ms;
  } else {
    show(baseExpr(), false);
    nextIdleAct = now + random(6000, 12000);
  }
}

template <size_t LEN>
ExprId pick(const ExprId (&set)[LEN], ExprId avoid) {
  ExprId e;
  do { e = set[random(LEN)]; } while (LEN > 1 && e == avoid);
  return e;
}

void updateBase(uint32_t now) {
  uint32_t quiet = now - lastInteraction;
  Base next = quiet > SLEEP_AFTER_MS ? Base::Asleep
            : quiet > SLEEPY_AFTER_MS ? Base::Sleepy
            : quiet > BORED_AFTER_MS ? Base::Bored
            : Base::Awake;
  if (next == base) return;
  base = next;
  if (reacting()) return;
  switch (base) {
    case Base::Bored: show(BORED, false); break;
    case Base::Sleepy: react({{YAWN, 2200}}, now); break;
    case Base::Asleep: show(SLEEP, false); break;
    default: show(NEUTRAL, false); break;
  }
}

void updateIdle(uint32_t now) {
  if (reacting() || holding || now < nextIdleAct) return;
  if (base == Base::Awake) {
    static const ExprId acts[] = {WHISTLE, CONTENT, HAPPY, CONFUSED, SMUG, SHY};
    ExprId e = acts[random(6)];
    react({{e, static_cast<uint16_t>(e == WHISTLE ? 3500 : 2000)}}, now, false);
  } else if (base == Base::Bored) {
    static const ExprId acts[] = {SAD, YAWN, WHISTLE, ANNOYED};
    react({{acts[random(4)], 2500}}, now, false);
  }
  nextIdleAct = now + random(7000, 16000);
}

// 반환값이 true면 이 터치는 깨우기에 쓰였으므로 제스처로 처리하지 않는다.
bool wakeUp(uint32_t now) {
  Base prev = base;
  lastInteraction = now;
  base = Base::Awake;
  if (prev == Base::Asleep) {
    react({{SURPRISED, 900}, {random(2) ? ANNOYED : HAPPY, 1800}}, now);
    return true;
  }
  if (prev == Base::Sleepy) {
    react({{HAPPY, 1500}}, now, false);
    Voice::wake();
    return true;
  }
  return false;
}

void onSingleTap(uint32_t now) {
  static const ExprId set[] = {HAPPY, JOY, WINK, EXCITED, SMUG, SHY};
  lastTapExpr = pick(set, lastTapExpr);
  react({{lastTapExpr, 2500}}, now);
}

void onDoubleTap(uint32_t now) {
  static const ExprId set[] = {SURPRISED, CONFUSED, SCARED};
  react({{pick(set, NEUTRAL), 2200}}, now);
}

void onLongPress(uint32_t now) {
  holding = true;
  nextPurr = now + PURR_INTERVAL_MS;
  react({{LOVE, 1000}}, now);
}

void onLongRelease(uint32_t now) {
  holding = false;
  react({{CONTENT, 2500}}, now);
}

void onAnnoyed(uint32_t now) {
  if (now - lastAngry < DIZZY_WINDOW_MS) {
    react({{DIZZY, 3000}, {CRY, 2500}}, now);
  } else {
    react({{ANGRY, 2500}, {ANNOYED, 1500}}, now);
  }
  lastAngry = now;
}

bool touchStable = false, touchRaw = false, longFired = false, tapPending = false;
uint32_t rawChangedAt = 0, pressStart = 0, lastRelease = 0;
uint32_t tapTimes[ANNOY_TAPS] = {0};
uint8_t tapHead = 0;

bool registerTap(uint32_t now) {
  tapTimes[tapHead] = now;
  tapHead = (tapHead + 1) % ANNOY_TAPS;
  uint32_t oldest = tapTimes[tapHead];
  if (oldest && now - oldest <= ANNOY_WINDOW_MS) {
    memset(tapTimes, 0, sizeof(tapTimes));
    return true;
  }
  return false;
}

void updateTouch(uint32_t now) {
  bool raw = digitalRead(TOUCH_PIN) == HIGH;
  if (raw != touchRaw) { touchRaw = raw; rawChangedAt = now; }

  if (now - rawChangedAt >= DEBOUNCE_MS && raw != touchStable) {
    touchStable = raw;
    if (touchStable) {
      pressStart = now;
      longFired = wakeUp(now);
      if (longFired) tapPending = false;
    } else {
      lastInteraction = now;
      if (longFired) {
        if (holding) onLongRelease(now);
      } else if (registerTap(now)) {
        tapPending = false;
        onAnnoyed(now);
      } else if (tapPending) {
        tapPending = false;
        onDoubleTap(now);
      } else {
        tapPending = true;
        lastRelease = now;
      }
    }
    return;
  }

  if (touchStable && !longFired && now - pressStart >= LONG_PRESS_MS) {
    longFired = true;
    tapPending = false;
    onLongPress(now);
  }
  if (tapPending && !touchStable && now - lastRelease > DOUBLE_TAP_GAP_MS) {
    tapPending = false;
    onSingleTap(now);
  }
  if (holding) {
    lastInteraction = now;
    if (now >= nextPurr && !Sound::busy()) {
      Voice::play(CONTENT);
      nextPurr = now + PURR_INTERVAL_MS;
    }
  }
}

void printHelp() {
  Serial.println("Send a number to preview an expression:");
  for (int i = 0; i < EXPR_COUNT; ++i) Serial.printf("  %2d %s\n", i, Face::name(static_cast<ExprId>(i)));
}

void updateSerial(uint32_t now) {
  static char buf[8];
  static uint8_t n = 0;
  while (Serial.available()) {
    char ch = Serial.read();
    if (ch == '\n' || ch == '\r') {
      if (!n) continue;
      buf[n] = 0;
      n = 0;
      if (isdigit(buf[0]) && atoi(buf) < EXPR_COUNT) {
        lastInteraction = now;
        base = Base::Awake;
        react({{static_cast<ExprId>(atoi(buf)), 4000}}, now);
      } else {
        printHelp();
      }
    } else if (n < sizeof(buf) - 1) {
      buf[n++] = ch;
    }
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(TOUCH_PIN, INPUT);
  randomSeed(esp_random());
  Sound::begin(BUZZER_PIN, VOLUME_PERCENT);

  Wire.begin(I2C_SDA, I2C_SCL);
  Wire.setClock(400000);
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C) &&
      !display.begin(SSD1306_SWITCHCAPVCC, 0x3D)) {
    Serial.println("SSD1306 not found");
  }

  playIntro(display, INTRO, sizeof(INTRO) / sizeof(INTRO[0]),
            [] { return digitalRead(TOUCH_PIN) == HIGH; });
  if (digitalRead(TOUCH_PIN) == HIGH) touchStable = touchRaw = longFired = true;

  uint32_t now = millis();
  face.begin(NEUTRAL);
  Voice::wake();
  lastInteraction = now;
  nextIdleAct = now + 8000;
}

void loop() {
  uint32_t now = millis();
  updateTouch(now);
  updateSerial(now);
  updateReaction(now);
  updateBase(now);
  updateIdle(now);
  Sound::update(now);
  face.setTalk(Sound::noteOn() && Voice::talks(face.expression()) ? 1.0f : 0.0f);
  face.update(now);
}
