#ifndef __SERVO_H_
#define __SERVO_H_


#include "gd32f4xx.h"

void servo_init(void);									//初始化PWM
void servo_set_angle(uint8_t angle);		//设置角度0~180

#endif
