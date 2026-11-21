#include <ESP32Servo.h>

#define PIN_LEFT_IN1   32
#define PIN_LEFT_IN2   33
#define PIN_LEFT_ENA   27
#define PIN_RIGHT_IN3  25
#define PIN_RIGHT_IN4  26
#define PIN_RIGHT_ENB  14

const int driveSpeed = 255;
const int invL = 0, invR = 1, swapLR = 0;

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

  ESP32PWM::allocateTimer(2);
  ESP32PWM::allocateTimer(3);

  leftPwm.attachPin(PIN_LEFT_ENA, 1000, 8);
  rightPwm.attachPin(PIN_RIGHT_ENB, 1000, 8);
  motorStop();
}

void loop() {
}
