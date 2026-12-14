#ifndef __RC522_H
#define __RC522_H

#include "gd32f4xx.h"

void rc522_init(void);
uint8_t rc522_read_card_id(uint8_t *id);
uint8_t rc522_get_version(void);
uint8_t rc522_read_reg_dbg(uint8_t addr);

#endif
