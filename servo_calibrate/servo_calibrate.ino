// Calibrate one SG90 servo at a time on GPIO 13, before fitting it to the hand.
// Library: ESP32Servo. Board package: esp32 3.3.12.
// Wiring: brown -> GND, red -> 5V (VIN), orange -> GPIO 13.
//
// Serial Monitor: 115200 baud. Type, then press Enter:
//   thumb, index, middle, ring, pinky or swivel  -> go to that servo's rest position
//   + or -                                       -> nudge 2 degrees
//   a number 0-180                               -> go to that angle
// When the horn sits right, write down the angle for REST_ANGLE in robot_hand.ino.
#include <ESP32Servo.h>

const int SERVO_PIN = 13;
const int N = 6;
const char* NAMES[N]  = {"thumb", "index", "middle", "ring", "pinky", "swivel"};
const int REST_ANGLE[N] = {15, 15, 15, 15, 15, 90};  // same as robot_hand.ino

Servo servo;
int current = -1, angle;

// Same pulse mapping as robot_hand.ino, so angles found here stay valid there.
void send() { servo.writeMicroseconds(500 + angle / 180.0 * 1900); }

// One degree at a time: a sudden jump can pull enough current to drop USB.
void moveTo(int target) {
  target = constrain(target, 0, 180);
  while (angle != target) {
    angle += target > angle ? 1 : -1;
    send();
    delay(15);
  }
  Serial.printf("%s at %d\n", NAMES[current], angle);
}

void setup() {
  Serial.begin(115200);
  servo.setPeriodHertz(50);
  Serial.println("Type a servo name: thumb, index, middle, ring, pinky, swivel");
}

void loop() {
  if (!Serial.available()) return;
  String text = Serial.readStringUntil('\n');
  text.trim();
  text.toLowerCase();
  if (text.length() == 0) return;

  for (int i = 0; i < N; i++) {
    if (text == NAMES[i]) {
      current = i;
      if (!servo.attached()) {  // first move: the servo's position is unknown, so it jumps
        angle = REST_ANGLE[i];
        servo.attach(SERVO_PIN, 500, 2400);
        send();
      }
      moveTo(REST_ANGLE[i]);
      return;
    }
  }

  if (current < 0) Serial.println("Type a servo name first");
  else if (text == "+") moveTo(angle + 2);
  else if (text == "-") moveTo(angle - 2);
  else if (isDigit(text[0])) moveTo(text.toInt());
  else Serial.println("Type a servo name, +, - or 0-180");
}
