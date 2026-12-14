#ifndef __FINGERPRINT_H
#define __FINGERPRINT_H

#include "gd32f4xx.h"

#define FINGERPRINT_ENROLL_SUCCESS 0U
#define FINGERPRINT_ENROLL_FAILED  1U
#define FINGERPRINT_ENROLL_BUSY    2U

void fingerprint_init(void);
uint8_t fingerprint_verify(void);
uint8_t fingerprint_enroll(uint16_t id);
uint8_t fingerprint_enroll_start(uint16_t id);
uint8_t fingerprint_enroll_process(void);
void fingerprint_send_cmd(void);
uint8_t fingerprint_check_response(void);

#endif
