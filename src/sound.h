#pragma once
#include <Arduino.h>

struct Note { uint16_t freq; uint16_t ms; };
struct Melody { const Note* notes; uint8_t len; };

#define MELODY(arr) Melody{arr, static_cast<uint8_t>(sizeof(arr) / sizeof(Note))}

namespace Sound {
void begin(uint8_t pin, uint8_t volumePercent);
void play(const Melody& m, float pitch = 1.0f, float tempo = 1.0f);
void stop();
void update(uint32_t now);
bool busy();
bool noteOn();
}
