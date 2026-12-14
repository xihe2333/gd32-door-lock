#ifndef __NFC_H
#define __NFC_H

#include "gd32f4xx.h"

void nfc_init(void);
uint8_t nfc_verify(void);   // 验证通过返回1，失败返回0

#endif
