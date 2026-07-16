#pragma once
#include <stdint.h>

class Controller {
public:
  Controller(float r, float Kp, float Kd, float Ki, float Ts);
  float PIDControl(float value);
  float getTarget() const { return r; }
  int32_t trapezoidControl(int32_t max, int32_t min, float ramp, float travel, float target);

private:
  float prevError = 0.0;
  float integral = 0.0;
  const float r;
  const float Kp;  
  const float Kd;
  const float Ki;
  const float Ts;
/*
#ifndef SPIKERT
  const int8_t pwm = 30;
  const float r = 50.0;
  const float Kp = 0.5;  
  const float Kd = 0.2;
  const float Ki = 0.0;
#else
  const int8_t pwm = 30;
  const float r = 25.0;
  const float Kp = 2.0;  
  const float Kd = 0.0;
  const float Ki = 0.0;
#endif
*/
};