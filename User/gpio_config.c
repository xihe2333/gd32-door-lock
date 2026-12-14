#include "gpio_config.h"

/* 通用 GPIO 配置：按端口参数选时钟，再设模式和输出参数。
   参数：port=GPIOA..GPIOI，pin=GPIO_PIN_x，mode=GPIO_MODE_*，
         pupd=上下拉，otype=推挽/开漏，speed=输出速度。
   只有输出和复用模式才需要设 otype/speed。 */
void gpio_config(uint32_t port, uint32_t pin, uint32_t mode, uint32_t pupd, uint32_t otype, uint32_t speed)
{
	if(port == GPIOA)
	{
		rcu_periph_clock_enable(RCU_GPIOA);
	}else if(port == GPIOB)
	{
		rcu_periph_clock_enable(RCU_GPIOB);
	}else if(port == GPIOC)
	{
		rcu_periph_clock_enable(RCU_GPIOC);
	}else if(port == GPIOD)
	{
		rcu_periph_clock_enable(RCU_GPIOD);
	}else if(port == GPIOE)
	{
		rcu_periph_clock_enable(RCU_GPIOE);
	}else if(port == GPIOF)
	{
		rcu_periph_clock_enable(RCU_GPIOF);
	}else if(port == GPIOG)
	{
		rcu_periph_clock_enable(RCU_GPIOG);
	}else if(port == GPIOH)
	{
		rcu_periph_clock_enable(RCU_GPIOH);
	}else if(port == GPIOI)
	{
		rcu_periph_clock_enable(RCU_GPIOI);
	}else
	{
		return;   /* 不支持的端口，直接返回不配置 */
	}
	gpio_mode_set(port, mode, pupd, pin);
	if(mode == GPIO_MODE_OUTPUT || mode == GPIO_MODE_AF)
	{
		gpio_output_options_set(port, otype, speed, pin);
	}
}
