#include "I2Cdev.h"
#include <Wire.h>;
#include <MPU6050.h>;
#include <TinyGPSPlus.h>;

const float MAX_RAD_S = 4.0;
const int PWM_MAX = 255;
const int PWM_MIN = 60;
const int TICKS_PER_REV = 20;

const int rightEncoder = 12;
const int leftEncoder  = 13;

volatile long enc_left  = 0;
volatile long enc_right = 0;

const int ENA = 33;
const int IN1 = 14;
const int IN2 = 27;

const int ENB = 32;
const int IN3 = 26;
const int IN4 = 25;


void IRAM_ATTR leftISR(){enc_left++;}

void IRAM_ATTR rightISR(){enc_right++;}

void setMotorRad(float wl, float wr)
{
  wl = constrain(wl / MAX_RAD_S, -1.0, 1.0);
  wr = constrain(wr / MAX_RAD_S, -1.0, 1.0);

  int pwm_l = abs(wl) * PWM_MAX;
  int pwm_r = abs(wr) * PWM_MAX;
  
  if (pwm_l > 0 && pwm_l < PWM_MIN) pwm_l = PWM_MIN;
  if (pwm_r > 0 && pwm_r < PWM_MIN) pwm_r = PWM_MIN;

  digitalWrite(IN1, wl >= 0);
  digitalWrite(IN2, wl < 0);
  analogWrite(ENA, pwm_l);

  digitalWrite(IN3, wr >= 0);
  digitalWrite(IN4, wr < 0);
  analogWrite(ENB, pwm_r);
}


void setup()
{

  Serial.begin(115200);

  
  while (!Serial) {}

  pinMode(ENA, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);

  pinMode(ENB, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  pinMode(leftEncoder, INPUT_PULLUP);
  pinMode(rightEncoder, INPUT_PULLUP);

  attachInterrupt(digitalPinToInterrupt(leftEncoder),  leftISR,  RISING);
  attachInterrupt(digitalPinToInterrupt(rightEncoder), rightISR, RISING);
}

void loop()
{
  if (Serial.available())
  {
    String cmd = Serial.readStringUntil('\n');

    if (cmd.startsWith("e"))
    {
      noInterrupts();
      long l = enc_left;
      long r = enc_right;
      enc_left  = 0;
      enc_right = 0;
      interrupts();

      Serial.print(l);
      Serial.print(" ");
      Serial.println(r);
    }
    else if (cmd.startsWith("m"))
    {
      float wl = 0.0, wr = 0.0;
      if (sscanf(cmd.c_str(), "m %f %f", &wl, &wr) == 2)
      {
        setMotorRad(wl, wr);
      }
    }
  }
}