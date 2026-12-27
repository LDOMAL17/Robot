// Robot hand: ESP32 + 6 servos (5 fingers + thumb rotation).
// Extends robot_finger.ino (pressure touch, eased relaxed motion).
// Use esp32 board package 3.3.12 (4.0.0 breaks touchRead). Library: ESP32Servo.
// NOT yet compiled or tested on hardware. Power servos from the 5V buck, not USB.
//
// STEP 1: CALIBRATE = true. Serial Monitor 115200, "Newline".
//         Type "<servo 0-5> <angle>" (e.g. "1 60"). Note each servo's rest
//         and closed angle, starting gentle and moving 10 at a time.
//         Stop if a servo buzzes.
// STEP 2: put the numbers in the tables, set CALIBRATE = false, upload.
#include <ESP32Servo.h>

const bool CALIBRATE = true;

const int N = 6;
//                           thumb   index   middle  ring    pinky   thumbRot
const char* NAMES[N]       = {"thumb", "index", "middle", "ring", "pinky", "thumbRot"};
const int SERVO_PINS[N]    = {12, 14, 27, 26, 25, 33};
// GPIO 12 is a boot pin: if upload or startup fails, unplug the thumb signal wire.
const float REST_ANGLE[N]  = {15, 15, 15, 15, 15, 90};  // relaxed; swivel 90 = thumb straight out
const float CLOSED_ANGLE[N]= {80, 80, 80, 80, 80, 145}; // per finger; may be below REST if mirrored
// Swivel: keep within 55 degrees of REST (145, or 35 if it swings the wrong
// way). Further and the simulated thumb hooks the index finger.
// Fingers trail slightly behind each other: more natural.
const float LAG[N]         = {1.0, 1.0, 0.9, 0.8, 0.7, 1.0};

const int GRIP_PIN = 4;    // press harder = curl further
const int POINT_PIN = 32;  // touch = point (only the index stays open)
const byte POINT_CLOSED = 0b111101;  // bit 0 = thumb ... bit 5 = thumbRot

const float SENSITIVITY = 2;           // as in robot_finger.ino
const float CURL_SPEED = 7, RELAX_SPEED = 4;
const float TOUCH_START = 0.92;

struct Pad {
  int pin;
  float smooth, loose, firm = 0.5;
  void begin() { smooth = loose = max((int)touchRead(pin), 1); }
  // 0 = not touched, 1 = firmest press. Same method as robot_finger.ino.
  float read() {
    float reading = max((int)touchRead(pin), 1);
    smooth += (reading - smooth) * 0.3;
    if (smooth > loose) loose += (smooth - loose) * 0.1;
    else if (smooth > loose * TOUCH_START) loose += (smooth - loose) * 0.002;
    firm = min(firm, smooth / loose);
    float start = 1 / (loose * TOUCH_START), full = 1 / (loose * firm);
    return constrain(SENSITIVITY * (1 / smooth - start) / (full - start), 0.0f, 1.0f);
  }
};

Pad grip = {GRIP_PIN}, point = {POINT_PIN};
Servo servos[N];
float ease1[N], ease2[N], angle[N];
unsigned long lastTime;

void moveTo(int i, float degrees) {
  servos[i].writeMicroseconds(500 + degrees / 180 * 1900);
}

// Calibration ramps 1 degree per 60 ms: a sudden jump can drop the USB link.
// A servo is attached only once commanded; its first move goes to REST first.
void rampTo(int i, int target) {
  if (!servos[i].attached()) {
    servos[i].setPeriodHertz(50);
    servos[i].attach(SERVO_PINS[i], 500, 2400);
    angle[i] = REST_ANGLE[i];
    moveTo(i, angle[i]);
    delay(500);
  }
  while (angle[i] != target) {
    angle[i] += target > angle[i] ? 1 : -1;
    moveTo(i, angle[i]);
    delay(60);
  }
}

// Tells a board reset (low uptime, 9 = brownout) from a dropped USB link.
void printStatus() {
  Serial.printf("up %lu ms, reset reason %d\n", millis(), (int)esp_reset_reason());
}

void setup() {
  Serial.begin(115200);
  for (int t = 0; t < 4; t++) ESP32PWM::allocateTimer(t);
  for (int i = 0; i < N; i++) {
    ease1[i] = ease2[i] = angle[i] = REST_ANGLE[i];
    if (CALIBRATE) continue;
    servos[i].setPeriodHertz(50);
    servos[i].attach(SERVO_PINS[i], 500, 2400);
    moveTo(i, angle[i]);
    delay(200);  // stagger so six servos don't jolt the supply together
  }
  if (CALIBRATE) {
    printStatus();
    Serial.println("Type '<servo 0-5> <angle 0-180>', e.g. 1 60");
    for (int i = 0; i < N; i++) Serial.printf("  %d = %s\n", i, NAMES[i]);
    return;
  }
  grip.begin();
  point.begin();
  lastTime = micros();
}

void loop() {
  if (CALIBRATE) {
    if (Serial.available()) {
      // Exactly two numbers, or nothing moves: line noise must not become "0 0".
      String line = Serial.readStringUntil('\n');
      int i, a;
      char extra;
      bool ok = sscanf(line.c_str(), "%d %d %c", &i, &a, &extra) == 2;
      if (ok && i >= 0 && i < N && a >= 0 && a <= 180) {
        rampTo(i, a);
        Serial.printf("%s -> %d\n", NAMES[i], a);
      } else {
        Serial.println("Try: 1 60");
        printStatus();
      }
    }
    return;
  }

  float press = grip.read();
  bool pointing = point.read() > 0.5;

  unsigned long now = micros();
  float seconds = (now - lastTime) / 1e6;
  lastTime = now;

  for (int i = 0; i < N; i++) {
    float level = pointing ? ((POINT_CLOSED >> i) & 1) : press;
    float target = REST_ANGLE[i] + (CLOSED_ANGLE[i] - REST_ANGLE[i]) * level;
    float closing = (CLOSED_ANGLE[i] - REST_ANGLE[i]) * (target - angle[i]);
    float k = 1 - exp(-(closing > 0 ? CURL_SPEED : RELAX_SPEED) * LAG[i] * seconds);
    ease1[i] += (target - ease1[i]) * k;
    ease2[i] += (ease1[i] - ease2[i]) * k;
    angle[i] += (ease2[i] - angle[i]) * k;
    moveTo(i, angle[i]);
  }
  delay(8);
}
