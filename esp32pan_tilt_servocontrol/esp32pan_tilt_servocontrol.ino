#include <WiFi.h>
#include <esp_now.h>
#include <WebServer.h>

// ===== Hotspot credentials (same as ESP32-CAM) =====
const char* ssid = "ULTRAWIFI_IMJ_2.4G";
const char* password = "Admin@1234567890";

// ===== Servo pins =====
const int PAN_PIN = 25;
const int TILT_PIN = 26;

// ===== PWM settings =====
const int PWM_FREQ = 50;
const int PWM_RES = 16;

WebServer server(80);

float ex;
float ey;
float pan = 90.0f;
float tilt = 90.0f;
float Kp = 0.06f; // increase if sluggish, decrease if twitchy
int deadband = 6; // pixels
float smooth = 0.35f; // 0..1 (higher = snappier)
bool invertTilt = false; // set true if tilt moves wrong direction
bool found = false;

void receiveCoordinates(){
  if (server.hasArg("ex")) {
    ex = server.arg("ex").toFloat();
}
  if (server.hasArg("ey")) {
    ey = server.arg("ey").toFloat();
}
  if (server.hasArg("found")) {
    found = server.arg("found").toInt();
  }
Serial.print("X: ");
Serial.print(pan);
Serial.print(" Y: ");
Serial.println(tilt);

Serial.print("EX: ");
Serial.print(ex);
Serial.print("EY: ");
Serial.println(ey);
}


// ===== Servo helpers (core 3.x) =====
int angleToUs(int angle) {
angle = constrain(angle, 0, 180);
return 500 + (int)((2400 - 500) * (angle / 180.0));
}
uint32_t usToDuty(int us) {
const int periodUs = 20000;
us = constrain(us, 400, 2600);
uint32_t maxDuty = (1UL << PWM_RES) - 1;
return (uint32_t)((us / (double)periodUs) * maxDuty);
}
void servoAttach(int pin) {
if (!ledcAttach(pin, PWM_FREQ, PWM_RES)) {
Serial.printf("LEDC attach failed on pin %d\n", pin);
while (true) delay(1000);
}
}
void servoWriteAngle(int pin, int angle) {
ledcWrite(pin, usToDuty(angleToUs(angle)));
}
void setup(){
  Serial.begin(115200);

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.println(WiFi.localIP());

    server.on("/coordinates", receiveCoordinates);
    server.begin();
  }
  // Servo init
servoAttach(PAN_PIN);
servoAttach(TILT_PIN);
servoWriteAngle(PAN_PIN, (int)pan);
servoWriteAngle(TILT_PIN, (int)tilt);
}

void loop() {
server.handleClient();
// Optional: if no face found, hold position
if (!found) return;
if (abs(ex) < deadband) ex = 0;
if (abs(ey) < deadband) ey = 0;
// MIRRORED PAN (facing each other)
float targetPan = constrain(pan - Kp * ex, 0.0f, 180.0f);
// Tilt sign toggle
float targetTilt = invertTilt
? constrain(tilt + Kp * ey, 0.0f, 180.0f)
: constrain(tilt - Kp * ey, 0.0f, 180.0f);
// Smooth motion
pan = pan + smooth * (targetPan - pan);
tilt = tilt + smooth * (targetTilt - tilt);
servoWriteAngle(PAN_PIN, (int)pan);
servoWriteAngle(TILT_PIN, (int)tilt);
}
