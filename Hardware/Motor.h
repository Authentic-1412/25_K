#ifndef __MOTOR_H
#define __MOTOR_H

void Motor_Init(void);
void LeftMotor_SetPWM(int16_t Speed);
void RightMotor_SetPWM(int16_t Speed);

#endif
