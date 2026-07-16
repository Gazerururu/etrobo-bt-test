#include "Controller.h"
#include <stdio.h>


/**
 * Controllerの制御パラメータを初期化する
 * @param r 目標値
 * @param Kp 比例ゲイン
 * @param Kd 微分ゲイン
 * @param Ki 積分ゲイン
 * @param Ts 制御周期 [s]
 */
Controller::Controller(float r, float Kp, float Kd, float Ki, float Ts): r(r), Kp(Kp), Kd(Kd), Ki(Ki), Ts(Ts) {
  printf("Controller Constructor\n");
}

/**
 * PID制御の出力値を計算する
 * @param value 現在値
 */
float Controller::PIDControl(float value) {
  //printf("Controller\n");
  float error = r - value;
  float derivative = (error - prevError) / Ts;
  integral += error * Ts;
  float output = Kp * error + Kd * derivative + Ki * integral;
  prevError = error;
  //printf("val: %f, ref - val: %f, Derivative: %f, Output: %f\n", value, error, derivative, output);
  return output;
}

/**
 * 台形制御でモーター出力を計算する
 * @param maxPw 最大パワー
 * @param minPw 最小パワー
 * @param ramp パワー上昇、下降に要する区間 [ヨー角[deg] or 直進量[mm]]
 * @param target 目標値 [ヨー角[deg] or 直進量[mm]]
 * @param traveled 現在までに進んだ値 [ヨー角[deg] or 直進量[mm]]
 * 
 */
int32_t Controller::trapezoidControl(int32_t maxPw, int32_t minPw, float ramp, float traveled, float target){
  float remain = target - traveled;
  if (traveled < 0) {
    traveled = 0;
  }

  if (remain < 0) {
    remain = 0;
  }

  int32_t accelPower = minPw + (maxPw - minPw) * traveled / ramp;
  if (accelPower > maxPw) {
    accelPower = maxPw;
  }

  int32_t decelPower = minPw + (maxPw - minPw) * remain / ramp;
  if (decelPower > maxPw) {
    decelPower = maxPw;
  }

  int32_t power = maxPw;
  if (accelPower < power) {
    power = accelPower;
  }
  if (decelPower < power) {
    power = decelPower;
  }
  if (power < minPw) {
    power = minPw;
  }

  return power;
}



//static int32_t 
