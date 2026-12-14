#ifndef _USART_H_
#define _USART_H_

#include "gd32f4xx.h"

extern uint8_t transmitter_buffer[];
extern uint8_t receiver_buffer[10];
#define ARRAYNUM(arr_name)		(uint32_t)(sizeof(arr_name)/sizeof(*(arr_name)))
#define TRANSMIT_SIZE		(ARRAYNUM(transmitter_buffer) - 1)//º∆À„¥Û–°
extern uint8_t transfersize;
extern uint8_t receivesize;
extern __IO uint8_t txcount;
extern __IO uint16_t rxcount;

void usart1_init(void);
void usart1_send_string(char *str);


#endif
