#include "bsp_usart.h"
#include "systick.h"

#define USART_TX_TIMEOUT_MS 3U

static uint8_t rx_buffer[USART_RX_BUF_SIZE];
static volatile uint16_t rx_count = 0;

void bsp_usart_init(void)
{
    rcu_periph_clock_enable(FINGERPRINT_GPIO_RCU);
    rcu_periph_clock_enable(FINGERPRINT_USART_RCU);
    gpio_af_set(FINGERPRINT_GPIO_PORT, FINGERPRINT_AF,
                FINGERPRINT_TX_PIN | FINGERPRINT_RX_PIN);
    gpio_mode_set(FINGERPRINT_GPIO_PORT, GPIO_MODE_AF, GPIO_PUPD_NONE,
                  FINGERPRINT_TX_PIN);
    gpio_output_options_set(FINGERPRINT_GPIO_PORT, GPIO_OTYPE_PP,
                            GPIO_OSPEED_50MHZ, FINGERPRINT_TX_PIN);
    gpio_mode_set(FINGERPRINT_GPIO_PORT, GPIO_MODE_AF, GPIO_PUPD_PULLUP,
                  FINGERPRINT_RX_PIN);
    usart_deinit(FINGERPRINT_USART);
    usart_baudrate_set(FINGERPRINT_USART, 57600U);
    usart_word_length_set(FINGERPRINT_USART, USART_WL_8BIT);
    usart_stop_bit_set(FINGERPRINT_USART, USART_STB_1BIT);
    usart_parity_config(FINGERPRINT_USART, USART_PM_NONE);
    usart_hardware_flow_rts_config(FINGERPRINT_USART, USART_RTS_DISABLE);
    usart_hardware_flow_cts_config(FINGERPRINT_USART, USART_CTS_DISABLE);
    usart_transmit_config(FINGERPRINT_USART, USART_TRANSMIT_ENABLE);
    usart_receive_config(FINGERPRINT_USART, USART_RECEIVE_ENABLE);
    rx_count = 0;
    usart_interrupt_enable(FINGERPRINT_USART, USART_INT_RBNE);
    nvic_irq_enable(USART0_IRQn, 0, 0);
    usart_enable(FINGERPRINT_USART);
}

uint8_t bsp_usart_send_byte(uint8_t data)
{
    uint32_t start = systick_get_tick();
    while (RESET == usart_flag_get(FINGERPRINT_USART, USART_FLAG_TBE)) {
        if ((uint32_t)(systick_get_tick() - start) >= USART_TX_TIMEOUT_MS) return 0;
    }
    usart_data_transmit(FINGERPRINT_USART, data);
    start = systick_get_tick();
    while (RESET == usart_flag_get(FINGERPRINT_USART, USART_FLAG_TBE)) {
        if ((uint32_t)(systick_get_tick() - start) >= USART_TX_TIMEOUT_MS) return 0;
    }
    return 1;
}

uint8_t bsp_usart_send_bytes(const uint8_t *data, uint16_t len)
{
    uint16_t i;
    if (data == 0 && len != 0) return 0;
    for (i = 0; i < len; i++) {
        if (!bsp_usart_send_byte(data[i])) return 0;
    }
    return 1;
}

uint16_t bsp_usart_get_rx_count(void)
{
    return rx_count;
}

void bsp_usart_clear_rx_buffer(void)
{
    uint32_t primask = __get_PRIMASK();
    __disable_irq();
    rx_count = 0;
    __set_PRIMASK(primask);
}

uint8_t *bsp_usart_get_rx_buffer(void)
{
    return rx_buffer;
}

uint16_t bsp_usart_take_rx_data(uint8_t *data, uint16_t capacity)
{
    uint32_t primask;
    uint16_t count;
    uint16_t i;
    if (data == 0 || capacity == 0) return 0;
    primask = __get_PRIMASK();
    __disable_irq();
    count = rx_count;
    if (count > capacity) count = capacity;
    for (i = 0; i < count; i++) data[i] = rx_buffer[i];
    rx_count = 0;
    __set_PRIMASK(primask);
    return count;
}

void USART0_IRQHandler(void)
{
    if (usart_interrupt_flag_get(FINGERPRINT_USART, USART_INT_FLAG_RBNE) != RESET) {
        uint8_t data = (uint8_t)usart_data_receive(FINGERPRINT_USART);
        if (rx_count < USART_RX_BUF_SIZE) {
            rx_buffer[rx_count++] = data;
        } else {
            rx_count = 0;
            rx_buffer[rx_count++] = data;
        }
    }
}
