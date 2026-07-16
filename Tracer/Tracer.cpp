#include "app.h"
#include "Hardware.h"
#include "Tracer.h"
#include <stdio.h>
#include <spike/pup/forcesensor.h>

volatile int32_t reflectValue = 0;
volatile bool traceRunning = false;

Tracer::Tracer() : controller(50.0f, 0.5f, 0.02f, 0.0f, 0.05f) {}

void Tracer::init() {
  printf("Tracer\n");
}

void Tracer::terminate() {
  printf("Stopped.\n");
  leftWheel.stop();
  rightWheel.stop();
}

void Tracer::run() {
  controlValue = controller.PIDControl(reflectValue);
  leftPower  = static_cast<int8_t>(pwm - controlValue);
  rightPower = static_cast<int8_t>(pwm + controlValue);
  leftWheel.setPower(leftPower);
  rightWheel.setPower(rightPower);
}

Tracer tracer;

void tracer_task(intptr_t exinf) {
  // ハブ左ボタンの立ち上がりエッジでトレース開始/停止をトグル
  static bool touchedPrev = false;
  bool touchedNow = pup_force_sensor_touched(touch_sensor);
  if (touchedNow && !touchedPrev) {
    traceRunning = !traceRunning;
    if (traceRunning) { tracer.init(); } else { tracer.terminate(); }
  }
  touchedPrev = touchedNow;

  reflectValue = pup_color_sensor_reflection(color_sensor); // 反射光はCのAPIで既存のcolor_sensorハンドルを共有

  if (traceRunning) {
  tracer.run();
  fprintf(fp, "%.2f,%d,%d,%d,%ld,%.2f\n", tracer.getControlValue(), tracer.getPwm(), tracer.getLeftPower(), tracer.getRightPower(), (long)reflectValue, tracer.getTarget());
  fflush(fp);
}
  ext_tsk();
}
