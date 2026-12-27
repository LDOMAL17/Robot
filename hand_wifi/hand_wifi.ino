// Move the hand from a phone or PC over Wi-Fi, so servo noise can't drop the control link.
// USB is only for power and uploading. Board package esp32 3.3.12, library ESP32Servo.
// 1. Upload, open Serial Monitor at 115200 and note the Wi-Fi password.
// 2. Join the network "RobotHand" and browse to http://192.168.4.1
// No servo moves until you press a button.
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <ESP32Servo.h>

const int N = 6;
const char* NAMES[N] = {"thumb", "index", "middle", "ring", "pinky", "swivel"};
const int PINS[N] = {12, 14, 27, 26, 25, 33};
const int REST[N] = {15, 15, 15, 15, 15, 90};
// Nothing outside these is ever sent. Widen only after watching the hand.
const int LOW_LIMIT[N]  = {15, 15, 15, 15, 15, 35};
const int HIGH_LIMIT[N] = {90, 90, 90, 90, 90, 145};

WebServer server(80);
Servo servos[N];
int angle[N];

void send(int i) { servos[i].writeMicroseconds(500 + angle[i] / 180.0 * 1900); }

void move(int i, int target) {
  target = constrain(target, LOW_LIMIT[i], HIGH_LIMIT[i]);
  if (!servos[i].attached()) {  // position unknown, so the first move jumps to rest
    angle[i] = REST[i];
    servos[i].attach(PINS[i], 500, 2400);
    send(i);
    delay(300);
  }
  while (angle[i] != target) {
    angle[i] += target > angle[i] ? 1 : -1;
    send(i);
    delay(25);
  }
}

void page() {
  String html = "<meta name=viewport content='width=device-width'><h2>Robot hand</h2>"
                "<p><a href=/stop><button>STOP (release all)</button></a></p>";
  for (int i = 0; i < N; i++) {
    String s = String(i);
    html += "<p>" + String(NAMES[i]) + " " + (servos[i].attached() ? String(angle[i]) : String("off"));
    html += " <a href='/move?s=" + s + "&d=-10'><button>-10</button></a>";
    html += " <a href='/move?s=" + s + "&d=10'><button>+10</button></a></p>";
  }
  server.send(200, "text/html", html);
}

void home() {  // redirect so reloading the page doesn't repeat a move
  server.sendHeader("Location", "/");
  server.send(303);
}

void setup() {
  Serial.begin(115200);
  // Random password kept on the board, so none is published with the code.
  Preferences prefs;
  prefs.begin("hand");
  String pass = prefs.getString("pass", "");
  WiFi.mode(WIFI_AP);  // radio on first, so esp_random() is truly random
  if (pass.length() != 10) {
    char buf[11];
    snprintf(buf, sizeof buf, "%010lu", (unsigned long)esp_random());
    pass = buf;
    prefs.putString("pass", pass);
  }
  WiFi.softAP("RobotHand", pass.c_str());
  WiFi.setTxPower(WIFI_POWER_8_5dBm);  // less current drawn from USB
  Serial.printf("Wi-Fi: RobotHand  password: %s  page: http://192.168.4.1\n", pass.c_str());

  server.on("/", page);
  server.on("/move", [] {
    String s = server.arg("s"), d = server.arg("d");
    int i = s.toInt();
    if (s.length() == 1 && isDigit(s[0]) && i < N && (d == "10" || d == "-10"))
      move(i, (servos[i].attached() ? angle[i] : REST[i]) + d.toInt());
    home();
  });
  server.on("/stop", [] {
    for (int i = 0; i < N; i++) servos[i].detach();
    home();
  });
  server.begin();
}

void loop() { server.handleClient(); }
