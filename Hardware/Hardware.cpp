#include "Hardware.h"

Motor leftWheel(EPort::PORT_B,  Motor::EDirection::COUNTERCLOCKWISE, true);
Motor rightWheel(EPort::PORT_A, Motor::EDirection::CLOCKWISE, true);
Motor armMotor(EPort::PORT_C);

ForceSensor forceSensor(EPort::PORT_D);
ColorSensor colorSensor(EPort::PORT_E);
UltrasonicSensor ultrasonicSensor(EPort::PORT_F);

IMU imu;
