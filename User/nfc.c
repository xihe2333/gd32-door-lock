#include "nfc.h"
#include "rc522.h"

/* 授权卡白名单：每行 4 字节 UID。刷卡时比对前 4 字节，命中即放行。
   更换授权卡时改这里。 */
static uint8_t whitelist[][4] = {
    {0xA1, 0xB2, 0xC3, 0xD4},
};

#define WHITELIST_SIZE  (sizeof(whitelist) / sizeof(whitelist[0]))

/* 初始化 NFC：底层是 RC522 的 SPI 初始化和芯片复位 */
void nfc_init(void)
{
    rc522_init();
}

/* 读一张卡并比对白名单。
   返回 1 = 授权卡（开锁），0 = 无卡 / 读卡失败 / 非授权卡。 */
uint8_t nfc_verify(void)
{
    uint8_t card_id[5];
    
    if (rc522_read_card_id(card_id) != 0) {
        return 0;
    }
    
    /* 逐项比对白名单（只比 UID 前 4 字节，第 5 字节是 BCC 校验） */
    for (int i = 0; i < WHITELIST_SIZE; i++) {
        if (card_id[0] == whitelist[i][0] &&
            card_id[1] == whitelist[i][1] &&
            card_id[2] == whitelist[i][2] &&
            card_id[3] == whitelist[i][3]) {
            return 1;
        }
    }
    
    return 0;
}
