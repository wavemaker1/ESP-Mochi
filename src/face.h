#pragma once
#include <Adafruit_SSD1306.h>

enum class EyeStyle : uint8_t { Normal, Heart, Star, Spiral, ArcUp, ArcDown };
enum class MouthStyle : uint8_t { Curve, Cat, Wave, None };

enum Extra : uint16_t {
  EX_NONE = 0,
  EX_BLUSH = 1 << 0,
  EX_SWEAT = 1 << 1,
  EX_TEAR = 1 << 2,
  EX_ZZZ = 1 << 3,
  EX_QUESTION = 1 << 4,
  EX_EXCLAIM = 1 << 5,
  EX_ANGER = 1 << 6,
  EX_SPARKLE = 1 << 7,
  EX_NOTE = 1 << 8,
  EX_HEARTS = 1 << 9,
  EX_SHAKE = 1 << 10,
};

// 모든 필드가 float여야 보간 루프가 동작한다.
struct FaceParams {
  float eyeW, eyeH, eyeR;
  float scaleL, scaleR;
  float lidInner, lidOuter, lidBottom;
  float eyeY;
  float mouthW, mouthCurve, mouthOpen, mouthY;
};

struct Expression {
  const char* name;
  FaceParams p;
  EyeStyle eyeL, eyeR;
  MouthStyle mouth;
  uint16_t extras;
  bool lookAround;
};

enum ExprId : uint8_t {
  NEUTRAL, HAPPY, JOY, LOVE, EXCITED, WINK, SMUG, SHY, CONTENT,
  SURPRISED, SCARED, CONFUSED, SAD, CRY, ANGRY, ANNOYED,
  BORED, SLEEPY, SLEEP, DIZZY, WHISTLE, YAWN,
  EXPR_COUNT
};

class Face {
 public:
  explicit Face(Adafruit_SSD1306& d) : d_(d) {}
  void begin(ExprId start);
  void setExpression(ExprId id);
  ExprId expression() const { return id_; }
  void setTalk(float level) { talkT_ = level; }
  void update(uint32_t now);
  static const char* name(ExprId id);

 private:
  void drawEye(float cx, float cy, bool left, EyeStyle style, float blink);
  void drawMouth(float mx, float my);
  void drawExtras(float lx, float rx, float ey, float bob);
  void curve(float x0, float x1, float y, float c);
  void thickLine(float x0, float y0, float x1, float y1);
  void arc(float cx, float cy, float r, float a0, float a1);
  void heart(float cx, float cy, float s);
  void star(float cx, float cy, float r, float rot);
  void drop(int x, int y);

  Adafruit_SSD1306& d_;
  ExprId id_ = NEUTRAL;
  const Expression* ex_ = nullptr;
  FaceParams cur_{}, tgt_{};
  float lookX_ = 0, lookY_ = 0, lookTX_ = 0, lookTY_ = 0;
  float talk_ = 0, talkT_ = 0;
  uint32_t now_ = 0, lastFrame_ = 0, nextBlink_ = 0, blinkStart_ = 0, nextLook_ = 0;
};
