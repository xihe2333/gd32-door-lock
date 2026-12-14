#ifndef _GPIO_CONFIG_H_
#define _GPIO_CONFIG_H_

#include "gd32f4xx.h"

void gpio_config(uint32_t port, uint32_t pin, uint32_t mode, uint32_t pupd, uint32_t otype, uint32_t speed);


#endif
