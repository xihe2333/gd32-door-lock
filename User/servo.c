#include "servo.h"

void servo_init(void)
{
    timer_parameter_struct timer_initpara;
    timer_oc_parameter_struct ocpara;

    rcu_periph_clock_enable(RCU_GPIOA);
    rcu_periph_clock_enable(RCU_TIMER0);
    gpio_af_set(GPIOA, GPIO_AF_1, GPIO_PIN_11);
    gpio_mode_set(GPIOA, GPIO_MODE_AF, GPIO_PUPD_NONE, GPIO_PIN_11);
    gpio_output_options_set(GPIOA, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_11);

    timer_struct_para_init(&timer_initpara);
    timer_initpara.prescaler = 168U - 1U;
    timer_initpara.alignedmode = TIMER_COUNTER_EDGE;
    timer_initpara.counterdirection = TIMER_COUNTER_UP;
    timer_initpara.period = 20000U - 1U;
    timer_initpara.clockdivision = TIMER_CKDIV_DIV1;
    timer_initpara.repetitioncounter = 0;
    timer_init(TIMER0, &timer_initpara);

    timer_channel_output_mode_config(TIMER0, TIMER_CH_3, TIMER_OC_MODE_PWM0);
    timer_channel_output_pulse_value_config(TIMER0, TIMER_CH_3, 1500U);
    timer_channel_output_shadow_config(TIMER0, TIMER_CH_3, TIMER_OC_SHADOW_DISABLE);
    timer_channel_output_polarity_config(TIMER0, TIMER_CH_3, TIMER_OC_POLARITY_HIGH);
    timer_channel_output_struct_para_init(&ocpara);
    ocpara.outputstate = TIMER_CCX_ENABLE;
    ocpara.outputnstate = TIMER_CCXN_DISABLE;
    ocpara.ocpolarity = TIMER_OC_POLARITY_HIGH;
    ocpara.ocnpolarity = TIMER_OCN_POLARITY_HIGH;
    ocpara.ocidlestate = TIMER_OC_IDLE_STATE_LOW;
    ocpara.ocnidlestate = TIMER_OCN_IDLE_STATE_LOW;
    timer_channel_output_config(TIMER0, TIMER_CH_3, &ocpara);
    timer_primary_output_config(TIMER0, ENABLE);
    timer_enable(TIMER0);
}

void servo_set_angle(uint8_t angle)
{
    uint16_t pulse;
    if (angle > 180U) angle = 180U;
    pulse = (uint16_t)(500U + ((uint32_t)angle * 2000U) / 180U);
    timer_channel_output_pulse_value_config(TIMER0, TIMER_CH_3, pulse);
}
