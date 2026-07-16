#pragma once
#ifdef __cplusplus

#include "Controller.h"

class Tracer {
public:
  Tracer();
  void run();
  void init();
  void terminate();
  int8_t getLeftPower() const { return leftPower; }
  int8_t getRightPower() const { return rightPower; }
  double getControlValue() const { return controlValue; }
  int8_t getPwm() const { return pwm; }
  float getTarget() const { return controller.getTarget(); }

private:
  Controller controller;
  const int8_t mThreshold = 20;
  int8_t leftPower = 0;
  int8_t rightPower = 0;
  double controlValue = 0.0;
#ifndef SPIKERT
  const int8_t pwm = 30;
#else
  const int8_t pwm = 60;
#endif
};

extern Tracer tracer;

extern "C" {
#endif
extern void tracer_task(intptr_t exinf);
#ifdef __cplusplus
}
#endif
