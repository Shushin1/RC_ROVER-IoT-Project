#include <WiFi.h>
#include <WebServer.h>
#include <ESP32Servo.h>
#include "dashboard.h"

#define PIN_LEFT_IN1   32
#define PIN_LEFT_IN2   33
#define PIN_LEFT_ENA   27
#define PIN_RIGHT_IN3  25
#define PIN_RIGHT_IN4  26
#define PIN_RIGHT_ENB  14

#define PIN_CAM_SERVO  13
#define PIN_SWEEPER    12
#define PIN_LOADER1    5
#define PIN_LOADER2    4
#define PIN_CLAW       19

#define PIN_BUZZER     17

#define PIN_TRIG       18
#define PIN_ECHO       23

#define CAM      0
#define SWEEPER  1
#define LOADER1  2
#define LOADER2  3
#define CLAW     4

Servo servos[5];
const int servoPins[5] = { PIN_CAM_SERVO, PIN_SWEEPER, PIN_LOADER1, PIN_LOADER2, PIN_CLAW };
float servoCur[5];
float servoTarget[5];

const int armUpL1 = 144, armUpL2 = 36;
const int armDnL1 = 0,   armDnL2 = 180;
const int clawOpenAngle = 0, clawCloseAngle = 90;
const int sweepRest = 0, sweepPush = 60;
const int camStep = 15;
const int servoSpeed = 120;
const int driveSpeed = 255;
const int invL = 0, invR = 1, swapLR = 0;

unsigned long lastServoUpdate = 0;

int angleToUs(float angle) {
  angle = constrain(angle, 0.0f, 180.0f);
  return 600 + (int)(angle * 2000.0f / 180.0f);
}

void updateServos() {
  float maxStep = servoSpeed * 0.02f;
  for (int i = 0; i < 5; i++) {
    float diff = servoTarget[i] - servoCur[i];
    if (i == SWEEPER || servoSpeed <= 0 || fabs(diff) <= maxStep) servoCur[i] = servoTarget[i];
    else if (diff > 0) servoCur[i] += maxStep;
    else servoCur[i] -= maxStep;
    servos[i].writeMicroseconds(angleToUs(servoCur[i]));
  }
}

void armUp()       { servoTarget[LOADER1] = armUpL1; servoTarget[LOADER2] = armUpL2; }
void armDown()     { servoTarget[LOADER1] = armDnL1; servoTarget[LOADER2] = armDnL2; }
void clawOpen()    { servoTarget[CLAW] = clawOpenAngle; }
void clawClose()   { servoTarget[CLAW] = clawCloseAngle; }
void sweeperPush() { servoTarget[SWEEPER] = sweepPush; }
void sweeperRest() { servoTarget[SWEEPER] = sweepRest; }

volatile bool buzzerRequest = false;

void playTone(int freq, int ms) {
  int halfPeriod = 500000 / freq;
  long cycles = (long)freq * ms / 1000;
  for (long i = 0; i < cycles; i++) {
    digitalWrite(PIN_BUZZER, HIGH);
    delayMicroseconds(halfPeriod);
    digitalWrite(PIN_BUZZER, LOW);
    delayMicroseconds(halfPeriod);
  }
}

void buzzerTask(void *param) {
  while (true) {
    if (buzzerRequest) {
      buzzerRequest = false;
      for (int i = 0; i < 3; i++) {
        playTone(1200, 120);
        playTone(700, 120);
      }
    }
    vTaskDelay(pdMS_TO_TICKS(20));
  }
}

String motorState = "STOPPED";
unsigned long lastDriveTime = 0;

ESP32PWM leftPwm;
ESP32PWM rightPwm;

void setSide(int in1, int in2, ESP32PWM &pwm, int speed) {
  digitalWrite(in1, speed > 0);
  digitalWrite(in2, speed < 0);
  pwm.write(constrain(abs(speed), 0, 255));
}

void setMotors(int left, int right) {
  if (swapLR) { int t = left; left = right; right = t; }
  if (invL) left = -left;
  if (invR) right = -right;
  setSide(PIN_LEFT_IN1, PIN_LEFT_IN2, leftPwm, left);
  setSide(PIN_RIGHT_IN3, PIN_RIGHT_IN4, rightPwm, right);
}

void motorStop() {
  setMotors(0, 0);
  motorState = "STOPPED";
}

#define P_IDLE    0
#define P_LOWER   1
#define P_GRAB    2
#define P_LIFT    3
#define P_RELEASE 4
#define P_SWEEP   5

bool autoPickupEnabled = false;
int pickupState = P_IDLE;
unsigned long pickupStart = 0;
float distanceCm = -1;
int objectHits = 0;
unsigned long lastSensorRead = 0;

void setPickupState(int s) {
  pickupState = s;
  pickupStart = millis();
}

void abortPickup() {
  if (pickupState != P_IDLE) {
    pickupState = P_IDLE;
    autoPickupEnabled = false;
  }
}

void startPickup() {
  motorStop();
  buzzerRequest = true;
  clawOpen();
  armDown();
  setPickupState(P_LOWER);
}

bool servoDone(int id) {
  return fabs(servoTarget[id] - servoCur[id]) < 0.5f;
}

void updatePickup() {
  bool moving = false;
  if (pickupState == P_LOWER) {
    moving = !servoDone(LOADER1) || !servoDone(LOADER2) || !servoDone(CLAW);
  } else if (pickupState == P_GRAB || pickupState == P_RELEASE) {
    moving = !servoDone(CLAW);
  } else if (pickupState == P_LIFT) {
    moving = !servoDone(LOADER1) || !servoDone(LOADER2);
  }

  if (moving) {
    pickupStart = millis();
    return;
  }

  unsigned long t = millis() - pickupStart;
  if (pickupState == P_LOWER && t >= 600) {
    clawClose();
    setPickupState(P_GRAB);
  } else if (pickupState == P_GRAB && t >= 600) {
    armUp();
    setPickupState(P_LIFT);
  } else if (pickupState == P_LIFT && t >= 600) {
    clawOpen();
    setPickupState(P_RELEASE);
  } else if (pickupState == P_RELEASE && t >= 600) {
    sweeperPush();
    setPickupState(P_SWEEP);
  } else if (pickupState == P_SWEEP && t >= 700) {
    sweeperRest();
    autoPickupEnabled = false;
    pickupState = P_IDLE;
  }
}

void readDistance() {
  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);

  long duration = pulseIn(PIN_ECHO, HIGH, 25000);
  if (duration == 0) distanceCm = -1;
  else distanceCm = duration * 0.034 / 2;

  if (autoPickupEnabled && pickupState == P_IDLE && distanceCm >= 4 && distanceCm <= 15) objectHits++;
  else objectHits = 0;

  if (objectHits >= 3) {
    objectHits = 0;
    startPickup();
  }
}

void drive(int left, int right, const char* name) {
  if (pickupState != P_IDLE) return;
  lastDriveTime = millis();
  motorState = name;
  setMotors(left, right);
}

void checkSafety() {
  if (motorState == "STOPPED") return;
  if (millis() - lastDriveTime > 2000 || WiFi.softAPgetStationNum() == 0) {
    motorStop();
    buzzerRequest = true;
  }
}

const char *ssid = "Rover-AP";
const char *password = "password123";

IPAddress local_ip(192, 168, 4, 1);
IPAddress gateway(192, 168, 4, 1);
IPAddress subnet(255, 255, 255, 0);

WebServer server(80);

String cameraIP = "192.168.4.50";
unsigned long lastCamPing = 0;

void sendOk() {
  server.send(200, "text/plain", "ok");
}

void handleStatus() {
  bool camOnline = (lastCamPing > 0 && millis() - lastCamPing < 25000);
  String json = "{";
  json += "\"motorState\":\"" + motorState + "\",";
  json += "\"wifiStations\":" + String(WiFi.softAPgetStationNum()) + ",";
  json += "\"cameraIP\":\"" + cameraIP + "\",";
  json += "\"cameraOnline\":" + String(camOnline ? "true" : "false") + ",";
  json += "\"distanceCm\":" + String(distanceCm, 1) + ",";
  json += "\"autoPickupEnabled\":" + String(autoPickupEnabled ? "true" : "false") + ",";
  json += "\"uptime\":" + String(millis() / 1000);
  json += "}";
  server.send(200, "application/json", json);
}

void handleAutoPickup() {
  bool enable = server.arg("enabled") == "1";
  if (!enable) abortPickup();
  autoPickupEnabled = enable;
  objectHits = 0;
  sendOk();
}

void handleCamRegister() {
  if (server.hasArg("ip")) {
    cameraIP = server.arg("ip");
    lastCamPing = millis();
  }
  sendOk();
}

void setupRoutes() {
  server.on("/", []() { server.send_P(200, "text/html", INDEX_HTML); });

  server.on("/fwd",   []() { drive(driveSpeed, driveSpeed, "FORWARD"); sendOk(); });
  server.on("/back",  []() { drive(-driveSpeed, -driveSpeed, "REVERSE"); sendOk(); });
  server.on("/left",  []() { drive(-driveSpeed, driveSpeed, "TURN LEFT"); sendOk(); });
  server.on("/right", []() { drive(driveSpeed, -driveSpeed, "TURN RIGHT"); sendOk(); });
  server.on("/stop",  []() {
    abortPickup();
    drive(0, 0, "STOPPED");
    sendOk();
  });
  server.on("/release", []() { drive(0, 0, "STOPPED"); sendOk(); });
  server.on("/api/keepalive", []() { lastDriveTime = millis(); sendOk(); });

  server.on("/cam_left",   []() { servoTarget[CAM] = constrain(servoTarget[CAM] + camStep, 0, 180); sendOk(); });
  server.on("/cam_right",  []() { servoTarget[CAM] = constrain(servoTarget[CAM] - camStep, 0, 180); sendOk(); });
  server.on("/cam_center", []() { servoTarget[CAM] = 90; sendOk(); });

  server.on("/arm_up",       []() { armUp(); sendOk(); });
  server.on("/arm_down",     []() { armDown(); sendOk(); });
  server.on("/claw_open",    []() { clawOpen(); sendOk(); });
  server.on("/claw_close",   []() { clawClose(); sendOk(); });
  server.on("/sweeper_rest", []() { sweeperRest(); sendOk(); });
  server.on("/sweeper_push", []() { sweeperPush(); sendOk(); });

  server.on("/horn", []() { buzzerRequest = true; sendOk(); });

  server.on("/api/status", handleStatus);
  server.on("/api/auto_pickup", handleAutoPickup);
  server.on("/api/cam_register", handleCamRegister);
}

void setup() {
  Serial.begin(115200);

  pinMode(PIN_LEFT_IN1, OUTPUT);
  pinMode(PIN_LEFT_IN2, OUTPUT);
  pinMode(PIN_RIGHT_IN3, OUTPUT);
  pinMode(PIN_RIGHT_IN4, OUTPUT);

  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  pinMode(PIN_BUZZER, OUTPUT);

  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2);
  ESP32PWM::allocateTimer(3);

  float startAngle[5] = { 90.0f, (float)sweepRest, (float)armUpL1, (float)armUpL2, (float)clawOpenAngle };
  for (int i = 0; i < 5; i++) {
    servos[i].setPeriodHertz(50);
    servos[i].attach(servoPins[i], 600, 2600);
    servoCur[i] = servoTarget[i] = startAngle[i];
    servos[i].writeMicroseconds(angleToUs(servoCur[i]));
  }

  leftPwm.attachPin(PIN_LEFT_ENA, 1000, 8);
  rightPwm.attachPin(PIN_RIGHT_ENB, 1000, 8);
  motorStop();

  xTaskCreate(buzzerTask, "buzzer", 2048, NULL, 1, NULL);

  WiFi.mode(WIFI_AP);
  WiFi.softAPConfig(local_ip, gateway, subnet);
  WiFi.softAP(ssid, password);
  Serial.print("Rover IP: ");
  Serial.println(WiFi.softAPIP());

  setupRoutes();
  server.begin();
}

void loop() {
  server.handleClient();

  unsigned long now = millis();

  if (now - lastServoUpdate >= 20) {
    lastServoUpdate = now;
    updateServos();
  }

  if (now - lastSensorRead >= 100) {
    lastSensorRead = now;
    readDistance();
  }

  if (pickupState != P_IDLE) updatePickup();
  checkSafety();
}
