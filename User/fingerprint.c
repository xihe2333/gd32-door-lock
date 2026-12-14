#include "fingerprint.h"
#include "bsp_usart.h"
#include "systick.h"

#define FP_RESPONSE_TIMEOUT_MS 500U
#define FP_ENROLL_WAIT_MS 1000U
#define FP_RX_ACCUM_SIZE 64U

static const uint8_t cmd_get_image[] = {
    0xEF, 0x01, 0xFF, 0xFF, 0xFF, 0xFF, 0x01, 0x00, 0x03, 0x01, 0x00, 0x00, 0x05
};
static const uint8_t cmd_gen_char1[] = {
    0xEF, 0x01, 0xFF, 0xFF, 0xFF, 0xFF, 0x01, 0x00, 0x04, 0x02, 0x01, 0x00, 0x00, 0x08
};
static const uint8_t cmd_gen_char2[] = {
    0xEF, 0x01, 0xFF, 0xFF, 0xFF, 0xFF, 0x01, 0x00, 0x04, 0x02, 0x02, 0x00, 0x00, 0x09
};
static const uint8_t cmd_reg_model[] = {
    0xEF, 0x01, 0xFF, 0xFF, 0xFF, 0xFF, 0x01, 0x00, 0x03, 0x05, 0x00, 0x00, 0x09
};
static const uint8_t cmd_search[] = {
    0xEF, 0x01, 0xFF, 0xFF, 0xFF, 0xFF, 0x01, 0x00, 0x08,
    0x04, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0E
};

static uint8_t response_data[FP_RX_ACCUM_SIZE];
static uint16_t response_count = 0;
static uint8_t verify_step = 0;
static uint32_t verify_started = 0;
static uint8_t enroll_step = 0;
static uint16_t enroll_id = 0;
static uint32_t enroll_started = 0;

enum {
    ENROLL_IDLE = 0,
    ENROLL_WAIT_IMAGE1,
    ENROLL_WAIT_CHAR1,
    ENROLL_WAIT_SECOND_IMAGE,
    ENROLL_WAIT_IMAGE2,
    ENROLL_WAIT_CHAR2,
    ENROLL_WAIT_MODEL,
    ENROLL_WAIT_STORE
};

static void reset_response_parser(void)
{
    response_count = 0;
}

static void discard_response_bytes(uint16_t count)
{
    uint16_t i;
    if (count >= response_count) {
        response_count = 0;
        return;
    }
    for (i = count; i < response_count; i++) response_data[i - count] = response_data[i];
    response_count = (uint16_t)(response_count - count);
}

static uint8_t take_response(uint8_t *confirm_code)
{
    uint8_t incoming[FP_RX_ACCUM_SIZE];
    uint16_t count = bsp_usart_take_rx_data(incoming, sizeof(incoming));
    uint16_t i;
    for (i = 0; i < count; i++) {
        if (response_count >= sizeof(response_data)) response_count = 0;
        response_data[response_count++] = incoming[i];
    }

    while (response_count >= 2U) {
        uint16_t packet_length;
        uint16_t total_length;
        uint16_t checksum = 0;
        uint16_t check_index;
        if (response_data[0] != 0xEF || response_data[1] != 0x01) {
            discard_response_bytes(1);
            continue;
        }
        if (response_count < 9U) return 0;
        packet_length = (uint16_t)(((uint16_t)response_data[7] << 8) | response_data[8]);
        if (packet_length < 3U || packet_length > (FP_RX_ACCUM_SIZE - 9U)) {
            discard_response_bytes(1);
            continue;
        }
        total_length = (uint16_t)(9U + packet_length);
        if (response_count < total_length) return 0;
        if (response_data[6] != 0x07) {
            discard_response_bytes(1);
            continue;
        }
        for (check_index = 6; check_index < total_length - 2U; check_index++) {
            checksum = (uint16_t)(checksum + response_data[check_index]);
        }
        if (response_data[total_length - 2U] != (uint8_t)(checksum >> 8) ||
            response_data[total_length - 1U] != (uint8_t)checksum) {
            discard_response_bytes(1);
            continue;
        }
        *confirm_code = response_data[9];
        discard_response_bytes(total_length);
        return 1;
    }
    return 0;
}

static uint8_t send_command(const uint8_t *command, uint16_t length)
{
    bsp_usart_clear_rx_buffer();
    reset_response_parser();
    return bsp_usart_send_bytes(command, length);
}

static uint8_t wait_response_blocking(uint8_t *confirm_code)
{
    uint32_t start = systick_get_tick();
    while ((uint32_t)(systick_get_tick() - start) < FP_RESPONSE_TIMEOUT_MS) {
        if (take_response(confirm_code)) return 1;
        __WFI();
    }
    return 0;
}

void fingerprint_init(void)
{
    bsp_usart_init();
    verify_step = 0;
    enroll_step = ENROLL_IDLE;
    reset_response_parser();
}

uint8_t fingerprint_verify(void)
{
    uint8_t confirm;
    if (!send_command(cmd_get_image, sizeof(cmd_get_image)) ||
        !wait_response_blocking(&confirm) || confirm != 0x00) return 0;
    if (!send_command(cmd_gen_char1, sizeof(cmd_gen_char1)) ||
        !wait_response_blocking(&confirm) || confirm != 0x00) return 0;
    if (!send_command(cmd_search, sizeof(cmd_search)) ||
        !wait_response_blocking(&confirm) || confirm != 0x00) return 0;
    return 1;
}

static void build_store_command(uint16_t id, uint8_t command[15])
{
    uint16_t sum = 0;
    uint8_t i;
    const uint8_t prefix[13] = {
        0xEF, 0x01, 0xFF, 0xFF, 0xFF, 0xFF, 0x01, 0x00, 0x06, 0x06,
        0x01, (uint8_t)(id >> 8), (uint8_t)id
    };
    for (i = 0; i < sizeof(prefix); i++) command[i] = prefix[i];
    for (i = 6; i < 13; i++) sum = (uint16_t)(sum + command[i]);
    command[13] = (uint8_t)(sum >> 8);
    command[14] = (uint8_t)sum;
}

uint8_t fingerprint_enroll_start(uint16_t id)
{
    if (id > 299U || enroll_step != ENROLL_IDLE) return 1;
    enroll_id = id;
    if (!send_command(cmd_get_image, sizeof(cmd_get_image))) return 1;
    enroll_step = ENROLL_WAIT_IMAGE1;
    enroll_started = systick_get_tick();
    return 0;
}

uint8_t fingerprint_enroll_process(void)
{
    uint8_t confirm;
    uint8_t command[15];
    uint32_t now = systick_get_tick();
    if (enroll_step == ENROLL_IDLE) return FINGERPRINT_ENROLL_FAILED;

    if (enroll_step == ENROLL_WAIT_SECOND_IMAGE) {
        if ((uint32_t)(now - enroll_started) < FP_ENROLL_WAIT_MS) return FINGERPRINT_ENROLL_BUSY;
        if (!send_command(cmd_get_image, sizeof(cmd_get_image))) {
            enroll_step = ENROLL_IDLE;
            return FINGERPRINT_ENROLL_FAILED;
        }
        enroll_step = ENROLL_WAIT_IMAGE2;
        enroll_started = now;
        return FINGERPRINT_ENROLL_BUSY;
    }

    if (take_response(&confirm)) {
        if (confirm != 0x00) {
            enroll_step = ENROLL_IDLE;
            return FINGERPRINT_ENROLL_FAILED;
        }
        switch (enroll_step) {
        case ENROLL_WAIT_IMAGE1:
            if (!send_command(cmd_gen_char1, sizeof(cmd_gen_char1))) break;
            enroll_step = ENROLL_WAIT_CHAR1;
            enroll_started = now;
            return FINGERPRINT_ENROLL_BUSY;
        case ENROLL_WAIT_CHAR1:
            enroll_step = ENROLL_WAIT_SECOND_IMAGE;
            enroll_started = now;
            return FINGERPRINT_ENROLL_BUSY;
        case ENROLL_WAIT_IMAGE2:
            if (!send_command(cmd_gen_char2, sizeof(cmd_gen_char2))) break;
            enroll_step = ENROLL_WAIT_CHAR2;
            enroll_started = now;
            return FINGERPRINT_ENROLL_BUSY;
        case ENROLL_WAIT_CHAR2:
            if (!send_command(cmd_reg_model, sizeof(cmd_reg_model))) break;
            enroll_step = ENROLL_WAIT_MODEL;
            enroll_started = now;
            return FINGERPRINT_ENROLL_BUSY;
        case ENROLL_WAIT_MODEL:
            build_store_command(enroll_id, command);
            if (!send_command(command, sizeof(command))) break;
            enroll_step = ENROLL_WAIT_STORE;
            enroll_started = now;
            return FINGERPRINT_ENROLL_BUSY;
        case ENROLL_WAIT_STORE:
            enroll_step = ENROLL_IDLE;
            return FINGERPRINT_ENROLL_SUCCESS;
        default:
            break;
        }
        enroll_step = ENROLL_IDLE;
        return FINGERPRINT_ENROLL_FAILED;
    }

    if ((uint32_t)(now - enroll_started) >= FP_RESPONSE_TIMEOUT_MS) {
        enroll_step = ENROLL_IDLE;
        reset_response_parser();
        bsp_usart_clear_rx_buffer();
        return FINGERPRINT_ENROLL_FAILED;
    }
    return FINGERPRINT_ENROLL_BUSY;
}

uint8_t fingerprint_enroll(uint16_t id)
{
    uint8_t result;
    if (fingerprint_enroll_start(id) != 0) return 1;
    do {
        result = fingerprint_enroll_process();
        if (result == FINGERPRINT_ENROLL_BUSY) __WFI();
    } while (result == FINGERPRINT_ENROLL_BUSY);
    return (result == FINGERPRINT_ENROLL_SUCCESS) ? 0 : 1;
}

void fingerprint_send_cmd(void)
{
    if (verify_step == 0 && send_command(cmd_get_image, sizeof(cmd_get_image))) {
        verify_step = 1;
        verify_started = systick_get_tick();
    }
}

uint8_t fingerprint_check_response(void)
{
    uint8_t confirm;
    uint32_t now = systick_get_tick();
    if (verify_step == 0) return 0;
    if (take_response(&confirm)) {
        if (confirm != 0x00) {
            verify_step = 0;
            return 0;
        }
        if (verify_step == 1) {
            if (!send_command(cmd_gen_char1, sizeof(cmd_gen_char1))) {
                verify_step = 0;
                return 0;
            }
            verify_step = 2;
            verify_started = now;
            return 0;
        }
        if (verify_step == 2) {
            if (!send_command(cmd_search, sizeof(cmd_search))) {
                verify_step = 0;
                return 0;
            }
            verify_step = 3;
            verify_started = now;
            return 0;
        }
        verify_step = 0;
        return (confirm == 0x00) ? 1 : 0;
    }
    if ((uint32_t)(now - verify_started) >= FP_RESPONSE_TIMEOUT_MS) {
        verify_step = 0;
        reset_response_parser();
        bsp_usart_clear_rx_buffer();
    }
    return 0;
}
