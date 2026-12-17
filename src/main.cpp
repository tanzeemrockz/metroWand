#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_GFX.h>
#include <Adafruit_NeoPixel.h>
#include <NimBLEDevice.h>

NimBLECharacteristic* pChar = nullptr;
Adafruit_NeoPixel tip(1, 5, NEO_GRB + NEO_KHZ800);
Adafruit_MPU6050 mpu;

const int BTN_PIN = 4;
const int HAPTIC_PIN = 18;
const int IR_PIN = 19;

void setTip(uint8_t r, uint8_t g, uint8_t b) {
  tip.setPixelColor(0, tip.Color(r, g, b));
  tip.show();
} 

void sendPacket(float ax, float ay, float az, float gx, float gy, float gz, int btn) {
  if (!pChar) return;
  char buf[64];
  snprintf(buf, sizeof(buf), "%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%d", ax, ay, az, gx, gy, gz, btn);
  pChar->setValue((uint8_t*)buf, strlen(buf));
  pChar->notify();
}

void showSpell(const char* spell) {
  Serial.println(spell);
}

void rumble(int ms) {
  digitalWrite(HAPTIC_PIN, HIGH);
  delay(ms);
  digitalWrite(HAPTIC_PIN, LOW);
}

class WandCmdCallback : public NimBLECharacteristicCallbacks {
  void onWrite(NimBLECharacteristic* pCharacteristic, NimBLEConnInfo& connInfo) override {
    std::string val = pCharacteristic->getValue();
    int r, g, b, ms;
    if (sscanf(val.c_str(), "%d,%d,%d,%d", &r, &g, &b, &ms) == 4) {
      setTip(r, g, b);
      if (ms > 0) rumble(ms);
    }
  }
};

void setup() {
  pinMode(HAPTIC_PIN, OUTPUT);
  Serial.begin(115200);
  pinMode(BTN_PIN, INPUT_PULLUP);
  pinMode(IR_PIN, OUTPUT);
  Wire.begin(21, 22);
  NimBLEDevice::init("metroWand");
  NimBLEServer* pServer = NimBLEDevice::createServer();
  NimBLEService* pService = pServer->createService("12345678-1234-1234-1234567890ab");
  pChar = pService->createCharacteristic("abcd1234-1234-1234-1234567890ab", NIMBLE_PROPERTY::NOTIFY);
  NimBLECharacteristic* pCmd = pService->createCharacteristic("dcba-4321-1234-1234-1234-1234567890ab", NIMBLE_PROPERTY::WRITE);
  pCmd->setCallbacks(new WandCmdCallback());
  pService->start();
  NimBLEDevice::getAdvertising()->start();
  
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
      setTip(0, 100, 255);
      digitalWrite(IR_PIN, HIGH);
    }

    sensors_event_t a, g, temp;
    mpu.getEvent(&a, &g, &temp);
    sendPacket(a.acceleration.x, a.acceleration.y, a.acceleration.z, g.gyro.x, g.gyro.y, g.gyro.z, 1);

  } else if (wasPressed) {
    digitalWrite(IR_PIN, LOW);
    sendPacket(0, 0, 0, 0, 0, 0, 0);
  }
  wasPressed = pressed;
  delay(20);
}