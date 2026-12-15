#include "face.h"
#include <math.h>

namespace {
constexpr int SCR_W = 128;
constexpr int SCR_H = 64;
constexpr float EYE_CY = 25;
constexpr float EYE_DX = 24;
constexpr float MOUTH_CY = 47;
constexpr uint32_t FRAME_MS = 20;
constexpr uint16_t FG = SSD1306_WHITE;
constexpr uint16_t BG = SSD1306_BLACK;

using E = EyeStyle;
using M = MouthStyle;

// eyeW eyeH eyeR | scaleL scaleR | lidInner lidOuter lidBottom | eyeY | mouthW curve open mouthY
const Expression EXPRS[EXPR_COUNT] = {
  {"neutral",   {26, 28,  8, 1, 1,    0,  0,  0,  0, 14,  2,  0, 0}, E::Normal,  E::Normal,  M::Curve, EX_NONE, true},
  {"happy",     {28, 28, 10, 1, 1,    0,  0, 12,  0, 18,  5,  0, 0}, E::Normal,  E::Normal,  M::Curve, EX_NONE, true},
  {"joy",       {28, 28,  8, 1, 1,    0,  0,  0,  0, 22,  4,  9, 0}, E::ArcUp,   E::ArcUp,   M::Curve, EX_SPARKLE, false},
  {"love",      {28, 28,  8, 1, 1,    0,  0,  0,  0, 16,  4,  0, 0}, E::Heart,   E::Heart,   M::Curve, EX_BLUSH | EX_HEARTS, false},
  {"excited",   {30, 30,  8, 1, 1,    0,  0,  0, -1, 22,  3,  8, 0}, E::Star,    E::Star,    M::Curve, EX_SPARKLE, false},
  {"wink",      {28, 28, 10, 1, 1,    0,  0, 10,  0, 16,  4,  0, 0}, E::Normal,  E::ArcUp,   M::Curve, EX_SPARKLE, false},
  {"smug",      {30, 28, 10, 1, 1,   10, 10,  8,  0, 18,  4,  0, 0}, E::Normal,  E::Normal,  M::Curve, EX_NONE, true},
  {"shy",       {24, 24,  8, 1, 1,    0,  0,  8,  5, 10,  2,  0, 0}, E::Normal,  E::Normal,  M::Curve, EX_BLUSH, false},
  {"content",   {28, 28,  8, 1, 1,    0,  0,  0,  0, 16,  3,  0, 0}, E::ArcDown, E::ArcDown, M::Cat,   EX_BLUSH, false},
  {"surprised", {32, 34, 12, 1, 1,    0,  0,  0, -2, 10,  0, 10, 2}, E::Normal,  E::Normal,  M::Curve, EX_EXCLAIM, false},
  {"scared",    {22, 30,  6, 1, 1,    0,  7,  0,  0, 18, -1,  0, 1}, E::Normal,  E::Normal,  M::Wave,  EX_SWEAT | EX_SHAKE, false},
  {"confused",  {26, 28,  8, 1, 0.6,  0,  0,  0,  0, 14,  0,  0, 0}, E::Normal,  E::Normal,  M::Wave,  EX_QUESTION, false},
  {"sad",       {26, 24,  8, 1, 1,    0, 10,  0,  4, 14, -4,  0, 2}, E::Normal,  E::Normal,  M::Curve, EX_NONE, false},
  {"cry",       {26, 22,  8, 1, 1,    0, 10,  0,  4, 16, -4,  5, 2}, E::Normal,  E::Normal,  M::Curve, EX_TEAR, false},
  {"angry",     {30, 26,  6, 1, 1,   13,  0,  0,  0, 16, -3,  0, 0}, E::Normal,  E::Normal,  M::Curve, EX_ANGER, false},
  {"annoyed",   {28, 26,  6, 1, 1,   12,  6,  0,  2, 12, -1,  0, 0}, E::Normal,  E::Normal,  M::Curve, EX_ANGER, true},
  {"bored",     {28, 26,  8, 1, 1,    9,  9,  0,  4, 12,  0,  0, 0}, E::Normal,  E::Normal,  M::Curve, EX_NONE, true},
  {"sleepy",    {28, 12,  5, 1, 1,    0,  0,  0,  7, 10,  0,  3, 2}, E::Normal,  E::Normal,  M::Curve, EX_NONE, false},
  {"sleep",     {28,  5,  2, 1, 1,    0,  0,  0,  6, 10,  0,  3, 2}, E::Normal,  E::Normal,   M::Curve, EX_ZZZ, false},
  {"dizzy",     {26, 28,  8, 1, 1,    0,  0,  0,  0, 16,  0,  0, 0}, E::Spiral,  E::Spiral,  M::Wave,  EX_SWEAT, false},
  {"whistle",   {26, 26,  8, 1, 1,    0,  0,  8, -2,  7,  0,  5, 1}, E::Normal,  E::Normal,  M::Curve, EX_NOTE, true},
  {"yawn",      {30, 14,  7, 1, 1,    0,  0,  6,  3, 14,  0, 13, 0}, E::Normal,  E::Normal,  M::Curve, EX_NONE, false},
};

float lerpTo(float c, float t, float k) { return c + (t - c) * k; }
}

const char* Face::name(ExprId id) { return id < EXPR_COUNT ? EXPRS[id].name : "?"; }

void Face::begin(ExprId start) {
  id_ = start;
  ex_ = &EXPRS[start];
  tgt_ = ex_->p;
  cur_ = ex_->p;
  cur_.eyeH = 2;
}

void Face::setExpression(ExprId id) {
  if (id >= EXPR_COUNT) return;
  id_ = id;
  ex_ = &EXPRS[id];
  tgt_ = ex_->p;
  if (!ex_->lookAround) lookTX_ = lookTY_ = 0;
}

void Face::update(uint32_t now) {
  if (now - lastFrame_ < FRAME_MS) return;
  lastFrame_ = now;
  now_ = now;

  float* c = &cur_.eyeW;
  const float* t = &tgt_.eyeW;
  for (size_t i = 0; i < sizeof(FaceParams) / sizeof(float); ++i) c[i] = lerpTo(c[i], t[i], 0.3f);

  if (now >= nextBlink_) {
    blinkStart_ = now;
    nextBlink_ = now + (random(100) < 15 ? 260 : random(2000, 6000));
  }
  uint32_t bp = now - blinkStart_;
  float blink = 1;
  if (bp < 70) blink = 1 - bp / 70.0f;
  else if (bp < 140) blink = (bp - 70) / 70.0f;
  blink = fmaxf(blink, 0.08f);

  if (ex_->lookAround && now >= nextLook_) {
    if (random(100) < 35) {
      lookTX_ = lookTY_ = 0;
    } else {
      lookTX_ = random(-100, 101) / 100.0f;
      lookTY_ = random(-60, 61) / 100.0f;
    }
    nextLook_ = now + random(900, 3500);
  }
  lookX_ = lerpTo(lookX_, lookTX_, 0.35f);
  lookY_ = lerpTo(lookY_, lookTY_, 0.35f);
  talk_ = lerpTo(talk_, talkT_, 0.5f);

  float bob = sinf(now * 0.0018f);
  float shake = (ex_->extras & EX_SHAKE) ? random(-1, 2) : 0;
  float ox = lookX_ * 14 + shake;
  float oy = lookY_ * 6 + bob;
  float ey = EYE_CY + cur_.eyeY + oy;
  float lx = SCR_W / 2 - EYE_DX + ox;
  float rx = SCR_W / 2 + EYE_DX + ox;

  d_.clearDisplay();
  drawEye(lx, ey, true, ex_->eyeL, blink);
  drawEye(rx, ey, false, ex_->eyeR, blink);
  drawMouth(SCR_W / 2 + ox * 0.5f, MOUTH_CY + cur_.mouthY + oy * 0.5f);
  drawExtras(lx, rx, ey, bob);
  d_.display();
}

void Face::drawEye(float cx, float cy, bool left, EyeStyle style, float blink) {
  float w = cur_.eyeW;
  float h = cur_.eyeH * (left ? cur_.scaleL : cur_.scaleR);

  switch (style) {
    case E::Normal: {
      if (cur_.eyeH >= 8) h *= blink;
      int iw = lroundf(w);
      int ih = max(2, (int)lroundf(h));
      int x0 = lroundf(cx - w / 2);
      int y0 = lroundf(cy - h / 2);
      int r = min((int)lroundf(cur_.eyeR), min(iw, ih) / 2);
      d_.fillRoundRect(x0, y0, iw, ih, r, FG);

      float sc = h / fmaxf(cur_.eyeH, 1);
      int cutIn = lroundf(cur_.lidInner * sc);
      int cutOut = lroundf(cur_.lidOuter * sc);
      int cl = left ? cutOut : cutIn;
      int cr = left ? cutIn : cutOut;
      if (cl > 0 || cr > 0) {
        d_.fillTriangle(x0 - 1, y0 - 1, x0 + iw, y0 - 1, x0 - 1, y0 + cl, BG);
        d_.fillTriangle(x0 + iw, y0 - 1, x0 - 1, y0 + cl, x0 + iw, y0 + cr, BG);
      }
      int cb = lroundf(cur_.lidBottom * sc);
      if (cb > 0) d_.fillRoundRect(x0 - 1, y0 + ih - cb, iw + 2, ih, r, BG);
      break;
    }
    case E::Heart:
      heart(cx, cy, w * (1 + 0.08f * sinf(now_ * 0.012f)));
      break;
    case E::Star:
      star(cx, cy, w * 0.6f, 0.15f * sinf(now_ * 0.006f));
      break;
    case E::Spiral: {
      float ph = now_ * 0.008f * (left ? 1 : -1);
      float px = cx, py = cy;
      for (int i = 1; i <= 36; ++i) {
        float a = ph + i * 0.4f;
        float rr = i * 0.38f;
        float x = cx + rr * cosf(a), y = cy + rr * sinf(a);
        d_.drawLine(px, py, x, y, FG);
        d_.drawLine(px + 1, py, x + 1, y, FG);
        px = x;
        py = y;
      }
      break;
    }
    case E::ArcUp:
      arc(cx, cy + w * 0.3f, w * 0.45f, PI * 1.15f, PI * 1.85f);
      break;
    case E::ArcDown:
      arc(cx, cy - w * 0.3f, w * 0.45f, PI * 0.15f, PI * 0.85f);
      break;
  }
}

void Face::drawMouth(float mx, float my) {
  float w = cur_.mouthW;
  float c = cur_.mouthCurve;
  float o = cur_.mouthOpen + talk_ * 5;

  switch (ex_->mouth) {
    case M::None:
      return;
    case M::Cat:
      curve(mx - w / 2, mx, my, 3);
      curve(mx, mx + w / 2, my, 3);
      return;
    case M::Wave: {
      const int n = 4;
      float seg = w / n;
      float x = mx - w / 2;
      for (int i = 0; i < n; ++i, x += seg) {
        float a = (i % 2) ? 2 : -2;
        thickLine(x, my + a, x + seg, my - a);
      }
      return;
    }
    case M::Curve:
      if (o < 1.5f) {
        curve(mx - w / 2, mx + w / 2, my, c);
        return;
      }
      w = fmaxf(w, 8);
      float upper = constrain(0.5f - c / 8, 0.0f, 0.5f);
      for (int x = lroundf(mx - w / 2); x <= lroundf(mx + w / 2); ++x) {
        float u = (x - mx) / (w / 2);
        float k = sqrtf(fmaxf(0, 1 - u * u));
        float base = my + c * (1 - u * u);
        int top = lroundf(base - o * k * upper);
        int bot = lroundf(base + o * k * (1 - upper)) + 1;
        d_.drawFastVLine(x, top, bot - top + 1, FG);
      }
      return;
  }
}

void Face::drawExtras(float lx, float rx, float ey, float bob) {
  const uint16_t ex = ex_->extras;
  const uint32_t t = now_;
  d_.setTextColor(FG);

  if (ex & EX_BLUSH) {
    for (int side = 0; side < 2; ++side) {
      int bx = side ? rx + 5 : lx - 15;
      int by = ey + 15;
      for (int i = 0; i < 3; ++i) d_.drawLine(bx + i * 4, by + 3, bx + i * 4 + 3, by, FG);
    }
  }
  if (ex & EX_SWEAT) drop(rx + 18, 6 + (t / 60) % 12);
  if (ex & EX_TEAR) {
    int span = max(1, SCR_H - (int)ey - 14);
    drop(lx - 8, ey + 12 + (t / 35) % span);
    drop(rx + 8, ey + 12 + (t / 35 + span / 2) % span);
  }
  if (ex & EX_ZZZ) {
    for (int i = 0; i < 3; ++i) {
      int ph = (t / 40 + i * 16) % 48;
      d_.setTextSize(ph > 30 ? 2 : 1);
      d_.setCursor(100 + ph / 4, 34 - ph * 0.6f);
      d_.print('z');
    }
  }
  if (ex & EX_QUESTION) {
    d_.setTextSize(2);
    d_.setCursor(110, 2 + bob * 2);
    d_.print('?');
  }
  if (ex & EX_EXCLAIM) {
    d_.setTextSize(2);
    d_.setCursor(114, 2 + ((t / 120) % 2));
    d_.print('!');
  }
  if (ex & EX_ANGER && (t / 250) % 2) {
    d_.drawLine(104, 2, 107, 6, FG);
    d_.drawLine(114, 2, 111, 6, FG);
    d_.drawLine(104, 14, 107, 10, FG);
    d_.drawLine(114, 14, 111, 10, FG);
  }
  if (ex & EX_SPARKLE) {
    static const int8_t pos[][2] = {{8, 8}, {119, 10}, {114, 54}, {12, 52}};
    for (int i = 0; i < 4; ++i) {
      int ph = (t / 90 + i * 3) % 8;
      int s = ph < 4 ? ph : 8 - ph;
      if (!s) continue;
      d_.drawFastHLine(pos[i][0] - s, pos[i][1], s * 2 + 1, FG);
      d_.drawFastVLine(pos[i][0], pos[i][1] - s, s * 2 + 1, FG);
    }
  }
  if (ex & EX_NOTE) {
    int ph = (t / 30) % 40;
    int x = 106 + 3 * sinf(t * 0.006f);
    int y = 44 - ph;
    d_.fillCircle(x, y, 2, FG);
    d_.drawFastVLine(x + 2, y - 8, 8, FG);
    d_.drawLine(x + 2, y - 8, x + 5, y - 5, FG);
  }
  if (ex & EX_HEARTS) {
    for (int i = 0; i < 2; ++i) {
      int ph = (t / 35 + i * 25) % 50;
      float x = (i ? 114 : 13) + 2 * sinf(t * 0.005f + i);
      heart(x, 62 - ph, 9);
    }
  }
}

void Face::curve(float x0, float x1, float y, float c) {
  float w = fmaxf(x1 - x0, 1);
  bool first = true;
  int px = 0, py = 0;
  for (int x = lroundf(x0); x <= lroundf(x1); ++x) {
    float u = (x - x0) / w * 2 - 1;
    int yy = lroundf(y + c * (1 - u * u));
    if (!first) {
      d_.drawLine(px, py, x, yy, FG);
      d_.drawLine(px, py + 1, x, yy + 1, FG);
    }
    first = false;
    px = x;
    py = yy;
  }
}

void Face::thickLine(float x0, float y0, float x1, float y1) {
  int ax = lroundf(x0), ay = lroundf(y0), bx = lroundf(x1), by = lroundf(y1);
  d_.drawLine(ax, ay, bx, by, FG);
  d_.drawLine(ax + 1, ay, bx + 1, by, FG);
  d_.drawLine(ax, ay + 1, bx, by + 1, FG);
  d_.drawLine(ax + 1, ay + 1, bx + 1, by + 1, FG);
}

void Face::arc(float cx, float cy, float r, float a0, float a1) {
  for (float a = a0; a <= a1; a += 0.1f) {
    d_.fillCircle(lroundf(cx + r * cosf(a)), lroundf(cy + r * sinf(a)), 1, FG);
  }
}

void Face::heart(float cx, float cy, float s) {
  float r = s * 0.27f;
  d_.fillCircle(lroundf(cx - r), lroundf(cy - r * 0.4f), lroundf(r), FG);
  d_.fillCircle(lroundf(cx + r), lroundf(cy - r * 0.4f), lroundf(r), FG);
  d_.fillTriangle(lroundf(cx - r * 1.95f), lroundf(cy - r * 0.1f),
                  lroundf(cx + r * 1.95f), lroundf(cy - r * 0.1f),
                  lroundf(cx), lroundf(cy + r * 1.7f), FG);
}

void Face::star(float cx, float cy, float r, float rot) {
  float ri = r * 0.45f;
  for (int i = 0; i < 5; ++i) {
    float a0 = rot + i * TWO_PI / 5 - HALF_PI;
    float a1 = a0 + PI / 5;
    float a2 = a0 + TWO_PI / 5;
    d_.fillTriangle(cx, cy, cx + r * cosf(a0), cy + r * sinf(a0), cx + ri * cosf(a1), cy + ri * sinf(a1), FG);
    d_.fillTriangle(cx, cy, cx + ri * cosf(a1), cy + ri * sinf(a1), cx + r * cosf(a2), cy + r * sinf(a2), FG);
  }
}

void Face::drop(int x, int y) {
  d_.fillCircle(x, y, 2, FG);
  d_.fillTriangle(x - 2, y, x + 2, y, x, y - 5, FG);
}
