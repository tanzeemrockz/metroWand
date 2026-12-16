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
const int HAPTIC_PIN = 18;
const int IR_PIN = 19;

void setTip(uint8_t r, uint8_t g, uint8_t b) {
  tip.setPixelColor(0, tip.Color(r, g, b));
  tip.show();
} 

void showSpell(const char* spell) {
  Serial.println(spell);
}

void rumble(int ms) {
  digitalWrite(HAPTIC_PIN, HIGH);
  delay(ms);
  digitalWrite(HAPTIC_PIN, LOW);
}

void setup() {
  pinMode(HAPTIC_PIN, OUTPUT);
  Serial.begin(115200);
  pinMode(BTN_PIN, INPUT_PULLUP);
  pinMode(IR_PIN, OUTPUT);
  Wire.begin(21, 22);
  
  if (!mpu.begin()) {
    Serial.println("MPU6050 Not Found!");
    while (1) delay(10);
  }

  tip.begin();
  tip.show();

  Serial.println("metroWand ready! hold button to read motion.");
}

float samples[60];
int stepIdx = 0;
bool wasPressed = false, lumosOn = false;

void loop() {
  bool pressed = (digitalRead(BTN_PIN) == LOW);

  if (pressed) {
    if (!wasPressed) {
      stepIdx = 0;
      showSpell("Casting...");
      setTip(0, 100, 255);
      digitalWrite(IR_PIN, HIGH);
    }

    if (stepIdx < 10) {
      sensors_event_t a, g, temp;
      mpu.getEvent(&a, &g, &temp);
      int base = stepIdx * 6;
      samples[base + 0] = a.acceleration.x;
      samples[base + 1] = a.acceleration.y;
      samples[base + 2] = a.acceleration.z;
      samples[base + 3] = g.gyro.x;
      samples[base + 4] = g.gyro.y;
      samples[base + 5] = g.gyro.z;
      stepIdx++;
    }
  } else if (wasPressed) {
    int spell = predictSpell(samples);
    showSpell(SPELL_NAMES[spell]);
    digitalWrite(IR_PIN, LOW);
    rumble(150);

    if (spell == 0) {
      if (lumosOn) { setTip(0, 0, 0); lumosOn = false; }
      else         { setTip(255, 255, 255); lumosOn = true; }
    } else if (spell == 1) setTip(255, 0, 0);
    else if (spell == 2)   setTip(255, 180, 0);
    else if (spell == 3)   setTip(0, 220, 255);
    else if (spell == 4)   setTip(140, 0, 255);
    else if (spell == 5)   setTip(0, 255, 0);
  }

  wasPressed = pressed;
  delay(80);
}