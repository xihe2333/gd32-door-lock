#ifndef __KEYPAD_H
#define __KEYPAD_H

#include "gd32f4xx.h"

void keypad_init(void);
char keypad_scan(void);   // 返回按下的键值，没按返回 0

#endif
