#include "app.h"
#include "oled.h"
#include "servo.h"
#include "keypad.h"
#include "systick.h"
#include <stdio.h>
#ifdef USE_FINGERPRINT
#include "fingerprint.h"
#endif
#ifdef USE_NFC
#include "nfc.h"
#endif

#define PASSWORD_LEN 4
#define MAX_FAIL_COUNT 5
#define LOCK_TIME_MS 300000U
#define UNLOCK_TIME_MS 3000U
#define ERROR_TIME_MS 2000U

static system_state_t current_state = STATE_IDLE;
static uint8_t fail_count = 0;
static uint8_t password_buf[PASSWORD_LEN];
static uint8_t password_index = 0;
static uint32_t state_start_tick = 0;
static uint32_t lock_start_tick = 0;
static uint8_t state_entry_pending = 1;
static const uint8_t correct_password[PASSWORD_LEN] = {'1', '2', '3', '4'};
#ifdef USE_FINGERPRINT
static uint8_t enroll_started = 0;
static uint8_t enroll_result_shown = 0;
#endif

static void app_set_state(system_state_t next)
{
    if (current_state != next) {
        current_state = next;
        state_start_tick = systick_get_tick();
        state_entry_pending = 1;
    }
}

static void show_idle(void)
{
    char buf[PASSWORD_LEN + 1] = {0};
    uint8_t i;
    OLED_Clear();
    OLED_ShowCHinese(0, 0, 0);
    OLED_ShowCHinese(18, 0, 1);
    OLED_ShowCHinese(36, 0, 2);
    OLED_ShowCHinese(54, 0, 3);
    OLED_ShowCHinese(72, 0, 4);
    for (i = 0; i < password_index && i < PASSWORD_LEN; i++) buf[i] = '*';
    OLED_ShowString(0, 4, (u8 *)buf);
}

static void show_locked(void)
{
    OLED_Clear();
    OLED_ShowCHinese(0, 0, 7);
    OLED_ShowCHinese(18, 0, 8);
    OLED_ShowCHinese(36, 0, 9);
    OLED_ShowCHinese(0, 4, 0);
    OLED_ShowCHinese(18, 4, 10);
    OLED_ShowCHinese(36, 4, 11);
    OLED_ShowCHinese(54, 4, 12);
    OLED_ShowCHinese(72, 4, 13);
}

static void show_unlock(void)
{
    OLED_Clear();
    OLED_ShowCHinese(0, 2, 14);
    OLED_ShowCHinese(18, 2, 15);
    OLED_ShowCHinese(36, 2, 16);
    OLED_ShowCHinese(54, 2, 17);
}

static void show_error(void)
{
    char buf[16];
    OLED_Clear();
    OLED_ShowCHinese(0, 0, 3);
    OLED_ShowCHinese(18, 0, 4);
    OLED_ShowCHinese(36, 0, 5);
    OLED_ShowCHinese(54, 0, 6);
    (void)snprintf(buf, sizeof(buf), "Fail: %u/%u", (unsigned int)fail_count,
                  (unsigned int)MAX_FAIL_COUNT);
    OLED_ShowString(0, 4, (u8 *)buf);
}

#ifdef USE_FINGERPRINT
static void show_fingerprint_enroll_prompt(void)
{
    OLED_Clear();
    OLED_ShowCHinese(0, 0, 18);
    OLED_ShowCHinese(18, 0, 19);
    OLED_ShowCHinese(36, 0, 20);
    OLED_ShowCHinese(54, 0, 2);
    OLED_ShowCHinese(0, 2, 0);
    OLED_ShowCHinese(18, 2, 10);
    OLED_ShowCHinese(36, 2, 11);
}

static void show_fingerprint_enroll_result(uint8_t success)
{
    OLED_Clear();
    OLED_ShowCHinese(0, 0, 18);
    OLED_ShowCHinese(18, 0, 19);
    OLED_ShowCHinese(36, 0, 20);
    OLED_ShowCHinese(54, 0, 2);
    if (success) {
        OLED_ShowCHinese(72, 0, 21);
        OLED_ShowCHinese(90, 0, 22);
    } else {
        OLED_ShowCHinese(72, 0, 23);
        OLED_ShowCHinese(90, 0, 24);
    }
}
#endif

static uint8_t verify_password(void)
{
    uint8_t i;
    for (i = 0; i < PASSWORD_LEN; i++) {
        if (password_buf[i] != correct_password[i]) return 0;
    }
    return 1;
}

void app_init(void)
{
    OLED_Init();
    OLED_Clear();
    servo_init();
    keypad_init();
    servo_set_angle(0);
#ifdef USE_FINGERPRINT
    fingerprint_init();
#endif
#ifdef USE_NFC
    nfc_init();
#endif
    current_state = STATE_IDLE;
    state_start_tick = systick_get_tick();
    lock_start_tick = 0;
    state_entry_pending = 1;
    fail_count = 0;
    password_index = 0;
#ifdef USE_FINGERPRINT
    enroll_started = 0;
    enroll_result_shown = 0;
#endif
}

void app_run(void)
{
    char key;
    uint8_t last_password_index = 0xFF;
#ifdef USE_FINGERPRINT
    uint32_t last_fp_check = 0;
#endif
#ifdef USE_NFC
    uint32_t last_nfc_check = 0;
#endif

    while (1) {
        uint32_t now = systick_get_tick();
        switch (current_state) {
        case STATE_IDLE:
            state_entry_pending = 0;
            if (last_password_index != password_index) {
                show_idle();
                last_password_index = password_index;
            }
            key = keypad_scan();
            if (key != 0) {
                if (key == 'A') {
#ifdef USE_FINGERPRINT
                    show_fingerprint_enroll_prompt();
                    enroll_started = 0;
                    enroll_result_shown = 0;
                    app_set_state(STATE_FINGERPRINT_ENROLL);
#else
                    last_password_index = 0xFF;
#endif
                    break;
                }
                if (key >= '0' && key <= '9') {
                    if (password_index < PASSWORD_LEN) password_buf[password_index++] = (uint8_t)key;
                } else if (key == '#') {
                    if (password_index == PASSWORD_LEN) {
                        if (verify_password()) {
                            app_set_state(STATE_UNLOCK);
                        } else {
                            fail_count++;
                            password_index = 0;
                            if (fail_count >= MAX_FAIL_COUNT) {
                                lock_start_tick = now;
                                app_set_state(STATE_LOCKED);
                            } else {
                                app_set_state(STATE_ERROR);
                            }
                        }
                    }
                } else if (key == '*') {
                    password_index = 0;
                }
                break;
            }
#ifdef USE_FINGERPRINT
            if ((uint32_t)(now - last_fp_check) >= 1000U) {
                last_fp_check = now;
                fingerprint_send_cmd();
            }
            if (fingerprint_check_response()) {
                app_set_state(STATE_UNLOCK);
                break;
            }
#endif
#ifdef USE_NFC
            if ((uint32_t)(now - last_nfc_check) >= 500U) {
                last_nfc_check = now;
                if (nfc_verify()) {
                    app_set_state(STATE_UNLOCK);
                    break;
                }
            }
#endif
            break;

        case STATE_UNLOCK:
            if (state_entry_pending) {
                state_entry_pending = 0;
                show_unlock();
                servo_set_angle(90);
            }
            if ((uint32_t)(now - state_start_tick) >= UNLOCK_TIME_MS) {
                servo_set_angle(0);
                fail_count = 0;
                password_index = 0;
                last_password_index = 0xFF;
                app_set_state(STATE_IDLE);
            }
            break;

        case STATE_ERROR:
            if (state_entry_pending) {
                state_entry_pending = 0;
                show_error();
            }
            if ((uint32_t)(now - state_start_tick) >= ERROR_TIME_MS) {
                password_index = 0;
                last_password_index = 0xFF;
                app_set_state(STATE_IDLE);
            }
            break;

        case STATE_LOCKED:
            if (state_entry_pending) {
                state_entry_pending = 0;
                show_locked();
            }
            if ((uint32_t)(now - lock_start_tick) >= LOCK_TIME_MS) {
                fail_count = 0;
                password_index = 0;
                last_password_index = 0xFF;
                app_set_state(STATE_IDLE);
            }
            break;

#ifdef USE_FINGERPRINT
        case STATE_FINGERPRINT_ENROLL:
            if (!enroll_result_shown) {
                if (!enroll_started) {
                    if ((uint32_t)(now - state_start_tick) >= 1000U) {
                        if (fingerprint_enroll_start(0) != 0) {
                            show_fingerprint_enroll_result(0);
                            enroll_result_shown = 1;
                            state_start_tick = now;
                        } else {
                            enroll_started = 1;
                        }
                    }
                } else {
                    uint8_t result = fingerprint_enroll_process();
                    if (result != FINGERPRINT_ENROLL_BUSY) {
                        show_fingerprint_enroll_result((uint8_t)(result == FINGERPRINT_ENROLL_SUCCESS));
                        enroll_result_shown = 1;
                        state_start_tick = now;
                    }
                }
            } else if ((uint32_t)(now - state_start_tick) >= 2000U) {
                enroll_started = 0;
                enroll_result_shown = 0;
                password_index = 0;
                last_password_index = 0xFF;
                app_set_state(STATE_IDLE);
            }
            break;
#endif

        default:
            current_state = STATE_IDLE;
            state_entry_pending = 1;
            state_start_tick = now;
            break;
        }
        __WFI();
    }
}
