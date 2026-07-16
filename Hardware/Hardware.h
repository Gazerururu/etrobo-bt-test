#pragma once
#ifdef __cplusplus

#include "Motor.h"
#include "ColorSensor.h"
#include "ForceSensor.h"
#include "UltrasonicSensor.h"
#include "IMU.h"
using namespace spikeapi;

extern Motor leftWheel;
extern Motor rightWheel;
extern Motor armMotor;

extern ForceSensor forceSensor;
extern ColorSensor colorSensor;
extern UltrasonicSensor ultrasonicSensor;

extern IMU imu;

extern "C" {
#endif
#ifdef __cplusplus
}
#endif