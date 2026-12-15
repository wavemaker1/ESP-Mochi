#include "sound.h"

namespace {
constexpr uint8_t CH = 0;
constexpr uint8_t RES = 10;

uint32_t duty = 0;
const Note* seq = nullptr;
uint8_t len = 0, idx = 0;
uint32_t nextAt = 0;
bool on = false;
float pitchK = 1, tempoK = 1;

void out(uint16_t freq) {
  if (freq) {
    ledcChangeFrequency(CH, freq, RES);
    ledcWrite(CH, duty);
  } else {
    ledcWrite(CH, 0);
  }
  on = freq != 0;
}
}

namespace Sound {

void begin(uint8_t pin, uint8_t volumePercent) {
  duty = (1u << (RES - 1)) * volumePercent / 100;
  ledcSetup(CH, 2000, RES);
  ledcAttachPin(pin, CH);
  out(0);
}

void play(const Melody& m, float pitch, float tempo) {
  pitchK = pitch;
  tempoK = tempo;
  seq = m.notes;
  len = m.len;
  idx = 0;
  nextAt = 0;
  if (!seq) out(0);
}

void stop() {
  seq = nullptr;
  out(0);
}

void update(uint32_t now) {
  if (!seq || now < nextAt) return;
  if (idx >= len) {
    stop();
    return;
  }
  const Note& n = seq[idx++];
  out(n.freq ? static_cast<uint16_t>(n.freq * pitchK) : 0);
  nextAt = now + static_cast<uint32_t>(n.ms * tempoK);
}

bool busy() { return seq != nullptr; }
bool noteOn() { return on; }

}
