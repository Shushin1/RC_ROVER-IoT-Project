#include <ESP32Servo.h>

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

void setup() {
  Serial.begin(115200);

  pinMode(PIN_LEFT_IN1, OUTPUT);
  pinMode(PIN_LEFT_IN2, OUTPUT);
  pinMode(PIN_RIGHT_IN3, OUTPUT);
  pinMode(PIN_RIGHT_IN4, OUTPUT);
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
}

void loop() {
  unsigned long now = millis();

  if (now - lastServoUpdate >= 20) {
    lastServoUpdate = now;
    updateServos();
  }
}
