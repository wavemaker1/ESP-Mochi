#pragma once
#include <stdint.h>

#define CUTE_FONT_COUNT 2452
#define CUTE_FONT_HEIGHT 17
#define CUTE_FONT_ASCENT 13
#define CUTE_FONT_BPR 2

#ifdef __cplusplus
extern "C" {
#endif
extern const uint16_t CUTE_FONT_CODES[CUTE_FONT_COUNT];
extern const uint8_t CUTE_FONT_ADV[CUTE_FONT_COUNT];
extern const uint8_t CUTE_FONT_BITS[CUTE_FONT_COUNT * CUTE_FONT_HEIGHT * CUTE_FONT_BPR];
#ifdef __cplusplus
}
#endif
