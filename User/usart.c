#include "usart.h"

uint8_t transmitter_buffer[] = "HELLOWORLD";//定义发送数组
uint8_t receiver_buffer[10];//定义接收数组
uint8_t transfersize = TRANSMIT_SIZE;
uint8_t receivesize = 10;
__IO uint8_t txcount = 0; 
__IO uint16_t rxcount = 0; 

void usart1_init(void)
{
	//启用GPIO时钟
	rcu_periph_clock_enable(RCU_GPIOB);																						//使能GPIO时钟
	
	//开启USART时钟
	rcu_periph_clock_enable(RCU_USART1);																					//使能USART时钟
	gpio_af_set(GPIOB, GPIO_AF_7, GPIO_PIN_6);																		//复用功能7
	gpio_mode_set(GPIOB, GPIO_MODE_AF, GPIO_PUPD_NONE, GPIO_PIN_6);								//PB6配置成串口输出
	gpio_output_options_set(GPIOB, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_6);
	
	gpio_af_set(GPIOB, GPIO_AF_7, GPIO_PIN_7);																		//复用功能7
	gpio_mode_set(GPIOB, GPIO_MODE_AF, GPIO_PUPD_NONE, GPIO_PIN_7);								//PB7配置成串口输入
	gpio_output_options_set(GPIOB, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_7);
	
	//配置USART
	usart_deinit(USART1);																													//复位USART0配置
	usart_baudrate_set(USART1, 57600U);
	usart_word_length_set(USART1, USART_WL_8BIT);																	//8位数据位
	usart_stop_bit_set(USART1, USART_STB_1BIT);																		//1位停止位
	usart_parity_config(USART1, USART_PM_NONE);																		//无校验位
	
	usart_hardware_flow_rts_config(USART1, USART_RTS_DISABLE);
	usart_hardware_flow_cts_config(USART1, USART_CTS_DISABLE);
	
	usart_transmit_config(USART1, USART_TRANSMIT_ENABLE);													//使能发送
	usart_receive_config(USART1, USART_RECEIVE_ENABLE);														//使能接收
	usart_enable(USART1);																													//使能USART0
	
}

void usart1_send_string(char* str)
{
	
	while (*str)
	{
		usart_data_transmit(USART1, *str);
		while (RESET == usart_flag_get(USART1, USART_FLAG_TBE));
		str++;
	}
	
}
