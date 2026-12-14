#ifndef __APP_H
#define __APP_H

#include "gd32f4xx.h"

#define USE_FINGERPRINT
#define USE_NFC

typedef enum {
    STATE_IDLE,
    STATE_PASSWORD,
    STATE_UNLOCK,
    STATE_LOCKED,
    STATE_ERROR,
    STATE_FINGERPRINT_ENROLL
} system_state_t;

void app_init(void);
void app_run(void);

#endif
