#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <FluxGarage_RoboEyes.h>

constexpr uint8_t TOUCH_PIN = 1;
constexpr uint8_t BUZZER_PIN = 0;
constexpr uint8_t I2C_SDA = 6;
constexpr uint8_t I2C_SCL = 5;
constexpr uint8_t SCREEN_W = 128;
constexpr uint8_t SCREEN_H = 64;

constexpr uint8_t VOLUME_PERCENT = 20;
constexpr uint8_t BUZZER_CH = 0;
constexpr uint8_t BUZZER_RES = 10;

constexpr uint32_t DEBOUNCE_MS = 25;
constexpr uint32_t LONG_PRESS_MS = 800;
constexpr uint32_t DOUBLE_TAP_GAP_MS = 300;
constexpr uint32_t REACTION_MS = 3000;
constexpr uint32_t TIRED_AFTER_MS = 60000;
constexpr uint32_t SLEEP_AFTER_MS = 120000;
constexpr uint8_t ANNOY_TAPS = 5;
constexpr uint32_t ANNOY_WINDOW_MS = 3000;

Adafruit_SSD1306 display(SCREEN_W, SCREEN_H, &Wire, -1);
RoboEyes<Adafruit_SSD1306> eyes(display);

struct Note { uint16_t freq; uint16_t ms; };

const Note SND_WAKE[]    = {{1200, 60}, {0, 30}, {1800, 60}, {0, 30}, {2400, 90}};
const Note SND_HAPPY[]   = {{2000, 50}, {2600, 50}, {3200, 80}};
const Note SND_CURIOUS[] = {{1500, 70}, {0, 40}, {1500, 40}, {2200, 120}};
const Note SND_PURR[]    = {{700, 120}, {0, 60}, {800, 120}, {0, 60}, {700, 160}};
const Note SND_ANGRY[]   = {{400, 120}, {0, 40}, {350, 200}};
const Note SND_YAWN[]    = {{1400, 120}, {1100, 140}, {800, 200}};

const Note* sndSeq = nullptr;
uint8_t sndLen = 0, sndIdx = 0;
uint32_t sndNext = 0;

template <size_t LEN>
void playSound(const Note (&seq)[LEN]) {
  sndSeq = seq; sndLen = LEN; sndIdx = 0; sndNext = 0;
}

void buzzerOn(uint16_t freq) {
  ledcChangeFrequency(BUZZER_CH, freq, BUZZER_RES);
  ledcWrite(BUZZER_CH, (1u << (BUZZER_RES - 1)) * VOLUME_PERCENT / 100);
}

void buzzerOff() { ledcWrite(BUZZER_CH, 0); }

void updateSound(uint32_t now) {
  if (!sndSeq || now < sndNext) return;
  if (sndIdx >= sndLen) {
    buzzerOff();
    sndSeq = nullptr;
    return;
  }
  const Note& n = sndSeq[sndIdx++];
  if (n.freq) buzzerOn(n.freq); else buzzerOff();
  sndNext = now + n.ms;
}

enum class Mood { Idle, Happy, Curious, Petting, Angry, Tired, Sleeping };
Mood mood = Mood::Idle;
uint32_t moodUntil = 0;
uint32_t lastInteraction = 0;

void resetFace() {
  eyes.setMood(DEFAULT);
  eyes.setPosition(DEFAULT);
  eyes.setCuriosity(OFF);
  eyes.setSweat(OFF);
  eyes.setHFlicker(OFF);
  eyes.setVFlicker(OFF);
  eyes.setAutoblinker(ON, 3, 2);
  eyes.setIdleMode(ON, 2, 3);
}

void enterMood(Mood m, uint32_t now) {
  Mood prev = mood;
  mood = m;
  moodUntil = now + REACTION_MS;

  if (prev == Mood::Sleeping && m != Mood::Sleeping) eyes.open();

  switch (m) {
    case Mood::Idle:
      resetFace();
      break;
    case Mood::Happy:
      resetFace();
      eyes.setMood(HAPPY);
      eyes.anim_laugh();
      playSound(SND_HAPPY);
      break;
    case Mood::Curious:
      resetFace();
      eyes.setIdleMode(OFF);
      eyes.setCuriosity(ON);
      eyes.setPosition(random(2) ? E : W);
      eyes.anim_confused();
      playSound(SND_CURIOUS);
      break;
    case Mood::Petting:
      resetFace();
      eyes.setIdleMode(OFF);
      eyes.setMood(HAPPY);
      eyes.setPosition(DEFAULT);
      eyes.setVFlicker(ON, 2);
      playSound(SND_PURR);
      break;
    case Mood::Angry:
      resetFace();
      eyes.setIdleMode(OFF);
      eyes.setMood(ANGRY);
      eyes.setSweat(ON);
      eyes.setHFlicker(ON, 2);
      playSound(SND_ANGRY);
      break;
    case Mood::Tired:
      resetFace();
      eyes.setMood(TIRED);
      eyes.setIdleMode(OFF);
      eyes.setPosition(S);
      playSound(SND_YAWN);
      break;
    case Mood::Sleeping:
      eyes.setAutoblinker(OFF);
      eyes.setIdleMode(OFF);
      eyes.setMood(TIRED);
      eyes.close();
      break;
  }
  Serial.printf("mood -> %d\n", static_cast<int>(m));
}

bool touchStable = false, touchRaw = false;
uint32_t rawChangedAt = 0, pressStart = 0, lastRelease = 0;
bool longFired = false, tapPending = false;
uint32_t tapTimes[ANNOY_TAPS] = {0};
uint8_t tapHead = 0;

bool registerTapAndCheckAnnoyed(uint32_t now) {
  tapTimes[tapHead] = now;
  tapHead = (tapHead + 1) % ANNOY_TAPS;
  uint32_t oldest = tapTimes[tapHead];
  return oldest && now - oldest <= ANNOY_WINDOW_MS;
}

void onInteraction(uint32_t now) {
  lastInteraction = now;
  if (mood == Mood::Sleeping || mood == Mood::Tired) {
    enterMood(Mood::Idle, now);
    eyes.blink();
    playSound(SND_WAKE);
  }
}

void onSingleTap(uint32_t now) { enterMood(Mood::Happy, now); }
void onDoubleTap(uint32_t now) { enterMood(Mood::Curious, now); }
void onLongPress(uint32_t now) { enterMood(Mood::Petting, now); }

void updateTouch(uint32_t now) {
  bool raw = digitalRead(TOUCH_PIN) == HIGH;
  if (raw != touchRaw) { touchRaw = raw; rawChangedAt = now; }
  if (now - rawChangedAt < DEBOUNCE_MS || raw == touchStable) {
    if (touchStable && !longFired && now - pressStart >= LONG_PRESS_MS) {
      longFired = true;
      tapPending = false;
      onLongPress(now);
    }
    if (tapPending && !touchStable && now - lastRelease > DOUBLE_TAP_GAP_MS) {
      tapPending = false;
      onSingleTap(now);
    }
    return;
  }

  touchStable = raw;
  if (touchStable) {
    bool wasAsleep = (mood == Mood::Sleeping || mood == Mood::Tired);
    pressStart = now;
    longFired = false;
    onInteraction(now);
    if (wasAsleep) { tapPending = false; longFired = true; }
  } else {
    if (longFired) {
      if (mood == Mood::Petting) moodUntil = now + 1500;
      return;
    }
    lastRelease = now;
    if (registerTapAndCheckAnnoyed(now)) {
      tapPending = false;
      memset(tapTimes, 0, sizeof(tapTimes));
      enterMood(Mood::Angry, now);
    } else if (tapPending) {
      tapPending = false;
      onDoubleTap(now);
    } else {
      tapPending = true;
    }
  }
}

void updateMood(uint32_t now) {
  bool reacting = mood == Mood::Happy || mood == Mood::Curious ||
                  mood == Mood::Petting || mood == Mood::Angry;
  if (reacting && !(mood == Mood::Petting && touchStable) && now > moodUntil) {
    enterMood(Mood::Idle, now);
  }
  uint32_t quiet = now - lastInteraction;
  if (mood == Mood::Idle && quiet > TIRED_AFTER_MS) enterMood(Mood::Tired, now);
  if (mood == Mood::Tired && quiet > SLEEP_AFTER_MS) enterMood(Mood::Sleeping, now);
}

void setup() {
  Serial.begin(115200);
  pinMode(TOUCH_PIN, INPUT);
  ledcSetup(BUZZER_CH, 2000, BUZZER_RES);
  ledcAttachPin(BUZZER_PIN, BUZZER_CH);
  buzzerOff();
  randomSeed(esp_random());

  Wire.begin(I2C_SDA, I2C_SCL);
  Wire.setClock(400000);
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C) &&
      !display.begin(SSD1306_SWITCHCAPVCC, 0x3D)) {
    Serial.println("SSD1306 not found");
  }

  eyes.begin(SCREEN_W, SCREEN_H, 50);
  resetFace();
  eyes.open();
  playSound(SND_WAKE);
  lastInteraction = millis();
}

void loop() {
  uint32_t now = millis();
  updateTouch(now);
  updateMood(now);
  updateSound(now);
  eyes.update();
}
