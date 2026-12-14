#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_GFX.h>
#include <Adafruit_NeoPixel.h>
#include <wand_model.h>

Adafruit_NeoPixel tip(1, 5, NEO_GRB + NEO_KHZ800);
Adafruit_MPU6050 mpu;
const int BTN_PIN = 4;

void setTip(uint8_t r, uint8_t g, uint8_t b) {
  tip.setPixelColor(0, tip.Color(r, g, b));
  tip.show();
} 

void showSpell(const char* spell) {
  Serial.println(spell);
}

void setup() {
  Serial.begin(115200);
  pinMode(BTN_PIN, INPUT_PULLUP);
  Wire.begin(21, 22);
  
  if (!mpu.begin()) {
    Serial.println("MPU6050 Not Found!");
    while (1) delay(10);
  }

  tip.begin();
  tip.show();

  Serial.println("metroWand ready! hold button to read motion.");
}

float maxX = 0, maxY = 0, maxZ = 0;
bool wasPressed = false;

void loop() {
  bool pressed  = (digitalRead(BTN_PIN) == LOW);

  if (pressed) {
    if (!wasPressed) {
      maxX = maxY = maxZ = 0;
      showSpell("casting...");
      setTip(0, 100, 255);
    }
    sensors_event_t a, g, temp;
    mpu.getEvent(&a, &g, &temp);
    maxX = max(maxX, abs(a.acceleration.x));
    maxY = max(maxY, abs(a.acceleration.y));
    maxZ = max(maxZ, abs(a.acceleration.z));
  } else if (wasPressed) {
    if (maxZ > maxX && maxZ > maxY) {
      showSpell("LUMOS!");
      setTip(255, 255, 255);
    } else if (maxX > maxY) {
      showSpell("EXPELLIARMUS");
      setTip(255, 0, 0);
    } else {
      showSpell("ALOHOMORA");
      setTip(255, 180, 0);
    }
  }
  
  wasPressed = pressed;
  delay(50);
}
