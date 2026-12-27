// Touch the foil and all five fingers curl; let go and they open.
// Board package esp32 3.3.12, library ESP32Servo.
// Foil: one jumper wire on GPIO 32 (GPIO 35 has no touch sensing). Don't touch it while it starts.
// Orange wires: thumb 12, index 14, middle 27, ring 26, pinky 25. The swivel stays off.
// GPIO 12 is a boot pin: if upload or startup fails, unplug the thumb signal wire.
#include <ESP32Servo.h>

const int N = 5;
const int SERVO_PINS[N] = {12, 14, 27, 26, 25};
const int TOUCH_PIN = 32;

const float REST_ANGLE = 15;     // angle the horns were fitted at
const float CLOSED_ANGLE = 105;  // a quarter turn of pull; lower it if a servo buzzes when curled

const float CURL_SPEED = 7, RELAX_SPEED = 4;  // higher is quicker but pulls more power

Servo servos[N];
float angle = REST_ANGLE, smooth, loose;
bool touched = false;
unsigned long lastTime;

void moveAll() {
  for (int i = 0; i < N; i++) servos[i].writeMicroseconds(500 + angle / 180 * 1900);
}

void setup() {
  Serial.begin(115200);
  for (int i = 0; i < N; i++) {
    servos[i].setPeriodHertz(50);
    servos[i].attach(SERVO_PINS[i], 500, 2400);
    servos[i].writeMicroseconds(500 + angle / 180 * 1900);
    delay(300);  // one at a time, so they don't all pull current at once
  }
  float sum = 0;
  for (int i = 0; i < 20; i++) {
    sum += touchRead(TOUCH_PIN);
    delay(20);
  }
  loose = smooth = sum / 20;  // reading with nobody touching
  lastTime = micros();
}

void loop() {
  smooth += (touchRead(TOUCH_PIN) - smooth) * 0.3;
  // Two thresholds, so servo noise can't make the hand flutter. Readings drop when touched.
  if (smooth < loose * 0.7) touched = true;
  if (smooth > loose * 0.85) touched = false;

  unsigned long now = micros();
  float seconds = (now - lastTime) / 1e6;
  lastTime = now;
  float target = touched ? CLOSED_ANGLE : REST_ANGLE;
  angle += (target - angle) * (1 - exp(-(touched ? CURL_SPEED : RELAX_SPEED) * seconds));
  moveAll();

  Serial.printf("touch=%.0f loose=%.0f touched=%d angle=%.0f\n", smooth, loose, touched, angle);
  delay(8);
}
