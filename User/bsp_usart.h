#ifndef __BSP_USART_H
#define __BSP_USART_H

#include "gd32f4xx.h"
#include <stdint.h>

#define FINGERPRINT_USART       USART0
#define FINGERPRINT_USART_RCU   RCU_USART0
#define FINGERPRINT_GPIO_PORT   GPIOA
#define FINGERPRINT_GPIO_RCU    RCU_GPIOA
#define FINGERPRINT_TX_PIN      GPIO_PIN_9
#define FINGERPRINT_RX_PIN      GPIO_PIN_10
#define FINGERPRINT_AF          GPIO_AF_7
#define USART_RX_BUF_SIZE       64U

void bsp_usart_init(void);
uint8_t bsp_usart_send_byte(uint8_t data);
uint8_t bsp_usart_send_bytes(const uint8_t *data, uint16_t len);
uint16_t bsp_usart_get_rx_count(void);
void bsp_usart_clear_rx_buffer(void);
uint8_t *bsp_usart_get_rx_buffer(void);
uint16_t bsp_usart_take_rx_data(uint8_t *data, uint16_t capacity);

#endif
