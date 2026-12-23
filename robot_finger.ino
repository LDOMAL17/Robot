// Pressure-controlled robot finger: ESP32-WROOM + one SG90 servo.
// Use esp32 board package 3.3.12 (4.0.0 breaks touchRead).
// Servo: brown -> GND, red -> 5V (VIN), orange -> GPIO 13
// Touch pad: one jumper wire on GPIO 4, taped to foil under one layer of tape.
#include <ESP32Servo.h>

const int SERVO_PIN = 13;
const int TOUCH_PIN = 4;

const float REST_ANGLE = 15;     // a relaxed finger is slightly bent; 0 is straight
const float CLOSED_ANGLE = 180;  // servo maximum, for a loose string; back to 80 if you tighten it

// 1 = full curl needs your firmest press, 2 = half as much, 3 = a third.
const float SENSITIVITY = 2;

// Higher is quicker, but pulls more power. A hand grips faster than it relaxes.
const float CURL_SPEED = 7;
const float RELAX_SPEED = 4;

const float TOUCH_START = 0.92;  // a reading below this share of loose counts as touched

Servo finger;
float ease1 = REST_ANGLE, ease2 = REST_ANGLE, angle = REST_ANGLE;
float smooth;      // steadied touch reading
float loose;       // reading with nobody touching, learned as it runs
float firm = 0.5;  // firmest press seen, as a share of loose
unsigned long lastTime;

// Microseconds instead of whole degrees, so slow parts do not look steppy.
void moveTo(float degrees) {
  finger.writeMicroseconds(500 + degrees / 180 * 1900);
}

// 0 = not touched, 1 = full curl.
// It senses how much skin covers the pad, which grows as you press harder.
float readPress() {
  float reading = max((int)touchRead(TOUCH_PIN), 1);
  smooth += (reading - smooth) * 0.3;

  // Rises quickly and falls slowly, so starting up while touched fixes itself on release.
  if (smooth > loose) loose += (smooth - loose) * 0.1;
  else if (smooth > loose * TOUCH_START) loose += (smooth - loose) * 0.002;
  firm = min(firm, smooth / loose);

  // Contact area goes with 1 / reading.
  float start = 1 / (loose * TOUCH_START), full = 1 / (loose * firm);
  return constrain(SENSITIVITY * (1 / smooth - start) / (full - start), 0.0f, 1.0f);
}

void setup() {
  Serial.begin(115200);
  finger.setPeriodHertz(50);
  finger.attach(SERVO_PIN, 500, 2400);
  moveTo(angle);
  smooth = loose = max((int)touchRead(TOUCH_PIN), 1);
  lastTime = micros();
}

void loop() {
  float press = readPress();
  float target = REST_ANGLE + (CLOSED_ANGLE - REST_ANGLE) * press;

  unsigned long now = micros();
  float seconds = (now - lastTime) / 1e6;
  lastTime = now;

  // Each stage chases the one before: starts gently, speeds up, settles, never overshoots.
  float k = 1 - exp(-(target > angle ? CURL_SPEED : RELAX_SPEED) * seconds);
  ease1 += (target - ease1) * k;
  ease2 += (ease1 - ease2) * k;
  angle += (ease2 - angle) * k;
  moveTo(angle);

  Serial.printf("touch=%.0f press=%.2f angle=%.1f\n", smooth, press, angle);
  delay(8);
}
