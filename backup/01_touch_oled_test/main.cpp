#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

constexpr uint8_t TOUCH_PIN = 21;
constexpr uint8_t BUZZER_PIN = 20;
constexpr uint8_t I2C_SDA = 6;
constexpr uint8_t I2C_SCL = 5;
constexpr uint8_t SCREEN_W = 128;
constexpr uint8_t SCREEN_H = 64;
constexpr uint16_t TONE_HZ = 2000;
constexpr uint32_t DEBOUNCE_MS = 30;

Adafruit_SSD1306 display(SCREEN_W, SCREEN_H, &Wire, -1);
bool displayOk = false;

bool touched = false;
bool lastRead = false;
uint32_t lastChange = 0;
uint32_t touchCount = 0;

void drawScreen() {
  if (!displayOk) return;
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.printf("Touch count: %lu", touchCount);

  if (touched) {
    display.fillRoundRect(4, 16, SCREEN_W - 8, 44, 6, SSD1306_WHITE);
    display.setTextColor(SSD1306_BLACK);
    display.setTextSize(2);
    display.setCursor(22, 31);
    display.print("TOUCHED");
  } else {
    display.drawRoundRect(4, 16, SCREEN_W - 8, 44, 6, SSD1306_WHITE);
    display.setTextSize(2);
    display.setCursor(40, 31);
    display.print("IDLE");
  }
  display.display();
}

void setup() {
  Serial.begin(115200);
  pinMode(TOUCH_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  Wire.begin(I2C_SDA, I2C_SCL);
  for (uint8_t addr : {0x3C, 0x3D}) {
    if (display.begin(SSD1306_SWITCHCAPVCC, addr)) {
      displayOk = true;
      Serial.printf("SSD1306 found at 0x%02X\n", addr);
      break;
    }
  }
  if (!displayOk) Serial.println("SSD1306 not found");

  drawScreen();
}

void loop() {
  bool reading = digitalRead(TOUCH_PIN) == HIGH;
  if (reading != lastRead) {
    lastRead = reading;
    lastChange = millis();
  }

  if (millis() - lastChange >= DEBOUNCE_MS && reading != touched) {
    touched = reading;
    if (touched) {
      touchCount++;
      tone(BUZZER_PIN, TONE_HZ);
      Serial.println("Touch ON");
    } else {
      noTone(BUZZER_PIN);
      digitalWrite(BUZZER_PIN, LOW);
      Serial.println("Touch OFF");
    }
    drawScreen();
  }
  delay(5);
}
