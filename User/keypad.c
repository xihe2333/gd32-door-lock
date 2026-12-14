#include "keypad.h"
#include "systick.h"

#define ROW1_PIN GPIO_PIN_0
#define ROW2_PIN GPIO_PIN_1
#define ROW3_PIN GPIO_PIN_2
#define ROW4_PIN GPIO_PIN_3
#define COL1_PIN GPIO_PIN_12
#define COL2_PIN GPIO_PIN_13
#define COL3_PIN GPIO_PIN_14
#define COL4_PIN GPIO_PIN_15
#define KEY_DEBOUNCE_MS 10U
#define KEY_REPEAT_MS 150U

static const uint16_t row_pins[4] = {ROW1_PIN, ROW2_PIN, ROW3_PIN, ROW4_PIN};
static const uint16_t col_pins[4] = {COL1_PIN, COL2_PIN, COL3_PIN, COL4_PIN};
static const char key_map[4][4] = {
    {'1', '2', '3', 'A'}, {'4', '5', '6', 'B'},
    {'7', '8', '9', 'C'}, {'*', '0', '#', 'D'}
};
static char candidate_key = 0;
static char reported_key = 0;
static uint32_t candidate_since = 0;
static uint32_t last_report_tick = 0;

void keypad_init(void)
{
    rcu_periph_clock_enable(RCU_GPIOB);
    gpio_mode_set(GPIOB, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE,
                  ROW1_PIN | ROW2_PIN | ROW3_PIN | ROW4_PIN);
    gpio_output_options_set(GPIOB, GPIO_OTYPE_PP, GPIO_OSPEED_2MHZ,
                            ROW1_PIN | ROW2_PIN | ROW3_PIN | ROW4_PIN);
    gpio_mode_set(GPIOB, GPIO_MODE_INPUT, GPIO_PUPD_PULLUP,
                  COL1_PIN | COL2_PIN | COL3_PIN | COL4_PIN);
    gpio_bit_set(GPIOB, ROW1_PIN | ROW2_PIN | ROW3_PIN | ROW4_PIN);
    candidate_key = 0;
    reported_key = 0;
    candidate_since = systick_get_tick();
    last_report_tick = candidate_since - KEY_REPEAT_MS;
}

char keypad_scan(void)
{
    char raw_key = 0;
    uint8_t row;
    uint8_t col;
    uint32_t now;

    for (row = 0; row < 4; row++) {
        gpio_bit_reset(GPIOB, row_pins[row]);
        for (col = 0; col < 4; col++) {
            if (gpio_input_bit_get(GPIOB, col_pins[col]) == RESET) {
                raw_key = key_map[row][col];
                break;
            }
        }
        gpio_bit_set(GPIOB, row_pins[row]);
        if (raw_key != 0) break;
    }

    now = systick_get_tick();
    if (raw_key != candidate_key) {
        candidate_key = raw_key;
        candidate_since = now;
        return 0;
    }
    if ((uint32_t)(now - candidate_since) < KEY_DEBOUNCE_MS) return 0;
    if (raw_key == 0) {
        if (reported_key != 0) last_report_tick = now;
        reported_key = 0;
        return 0;
    }
    if (reported_key == 0 &&
        (uint32_t)(now - last_report_tick) >= KEY_REPEAT_MS) {
        reported_key = raw_key;
        last_report_tick = now;
        return raw_key;
    }
    return 0;
}
