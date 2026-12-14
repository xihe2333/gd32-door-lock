#include "rc522.h"
#include "systick.h"

#define RC522_SPI       SPI0
#define RC522_RCU_SPI   RCU_SPI0
#define RC522_RCU_GPIO  RCU_GPIOA
#define RC522_CS_PIN    GPIO_PIN_4
#define RC522_SCK_PIN   GPIO_PIN_5
#define RC522_MISO_PIN  GPIO_PIN_6
#define RC522_MOSI_PIN  GPIO_PIN_7
#define RC522_RST_PIN   GPIO_PIN_0
#define RC522_SPI_TIMEOUT_MS 2U
#define RC522_TRANSCEIVE_TIMEOUT_MS 25U

#define RC522_REG_COMMAND       0x01
#define RC522_REG_COM_IRQ       0x04
#define RC522_REG_ERROR         0x06
#define RC522_REG_FIFO_DATA     0x09
#define RC522_REG_FIFO_LEVEL    0x0A
#define RC522_REG_CONTROL       0x0C
#define RC522_REG_BIT_FRAMING   0x0D
#define RC522_REG_MODE          0x11
#define RC522_REG_TX_CONTROL    0x14
#define RC522_REG_TX_ASK        0x15
#define RC522_REG_T_MODE        0x2A
#define RC522_REG_T_PRESCALER   0x2B
#define RC522_REG_T_RELOAD_H    0x2C
#define RC522_REG_T_RELOAD_L    0x2D
#define RC522_REG_VERSION       0x37
#define PCD_IDLE                0x00
#define PCD_TRANSCEIVE          0x0C
#define PCD_RESETPHASE          0x0F
#define PICC_REQALL             0x52
#define PICC_ANTICOLL           0x93

#define RC522_CS_LOW()  gpio_bit_reset(GPIOA, RC522_CS_PIN)
#define RC522_CS_HIGH() gpio_bit_set(GPIOA, RC522_CS_PIN)
#define RC522_RST_LOW() gpio_bit_reset(GPIOA, RC522_RST_PIN)
#define RC522_RST_HIGH() gpio_bit_set(GPIOA, RC522_RST_PIN)

static uint8_t rc522_io_error = 0;

static uint8_t spi_read_write_byte(uint8_t data, uint8_t *received)
{
    uint32_t start = systick_get_tick();
    while (RESET == spi_i2s_flag_get(RC522_SPI, SPI_FLAG_TBE)) {
        if ((uint32_t)(systick_get_tick() - start) >= RC522_SPI_TIMEOUT_MS) return 0;
    }
    spi_i2s_data_transmit(RC522_SPI, data);
    start = systick_get_tick();
    while (RESET == spi_i2s_flag_get(RC522_SPI, SPI_FLAG_RBNE)) {
        if ((uint32_t)(systick_get_tick() - start) >= RC522_SPI_TIMEOUT_MS) return 0;
    }
    *received = (uint8_t)spi_i2s_data_receive(RC522_SPI);
    return 1;
}

static uint8_t rc522_write_reg(uint8_t addr, uint8_t data)
{
    uint8_t unused;
    RC522_CS_LOW();
    if (!spi_read_write_byte((uint8_t)((addr << 1) & 0x7E), &unused) ||
        !spi_read_write_byte(data, &unused)) {
        RC522_CS_HIGH();
        rc522_io_error = 1;
        return 0;
    }
    RC522_CS_HIGH();
    return 1;
}

static uint8_t rc522_read_reg(uint8_t addr)
{
    uint8_t data = 0;
    uint8_t unused;
    RC522_CS_LOW();
    if (!spi_read_write_byte((uint8_t)(((addr << 1) & 0x7E) | 0x80), &unused) ||
        !spi_read_write_byte(0x00, &data)) {
        RC522_CS_HIGH();
        rc522_io_error = 1;
        return 0;
    }
    RC522_CS_HIGH();
    return data;
}

static void rc522_set_bit(uint8_t addr, uint8_t mask)
{
    uint8_t value = rc522_read_reg(addr);
    if (!rc522_io_error) (void)rc522_write_reg(addr, (uint8_t)(value | mask));
}

static void rc522_clear_bit(uint8_t addr, uint8_t mask)
{
    uint8_t value = rc522_read_reg(addr);
    if (!rc522_io_error) (void)rc522_write_reg(addr, (uint8_t)(value & (uint8_t)(~mask)));
}

static void rc522_reset(void)
{
    RC522_RST_HIGH();
    delay_1ms(10);
    RC522_RST_LOW();
    delay_1ms(10);
    RC522_RST_HIGH();
    delay_1ms(10);
    (void)rc522_write_reg(RC522_REG_COMMAND, PCD_RESETPHASE);
    delay_1ms(10);
    (void)rc522_write_reg(RC522_REG_T_MODE, 0x8D);
    (void)rc522_write_reg(RC522_REG_T_PRESCALER, 0x3E);
    (void)rc522_write_reg(RC522_REG_T_RELOAD_L, 30);
    (void)rc522_write_reg(RC522_REG_T_RELOAD_H, 0);
    (void)rc522_write_reg(RC522_REG_TX_ASK, 0x40);
    (void)rc522_write_reg(RC522_REG_MODE, 0x3D);
    rc522_set_bit(RC522_REG_TX_CONTROL, 0x03);
}

static uint8_t rc522_to_card(uint8_t command, uint8_t *send_data,
                             uint8_t send_len, uint8_t *recv_data,
                             uint16_t *recv_len)
{
    uint8_t wait_irq = 0;
    uint8_t irq = 0;
    uint8_t status = 1;
    uint16_t i;
    uint32_t start;
    uint16_t capacity = (recv_len != 0) ? *recv_len : 0;

    if (command == PCD_TRANSCEIVE) wait_irq = 0x30;
    (void)rc522_write_reg(RC522_REG_COM_IRQ, 0x80);
    rc522_clear_bit(RC522_REG_COM_IRQ, 0x80);
    rc522_set_bit(RC522_REG_FIFO_LEVEL, 0x80);
    (void)rc522_write_reg(RC522_REG_COMMAND, PCD_IDLE);
    if (rc522_io_error) return 1;
    for (i = 0; i < send_len; i++) {
        (void)rc522_write_reg(RC522_REG_FIFO_DATA, send_data[i]);
        if (rc522_io_error) return 1;
    }
    (void)rc522_write_reg(RC522_REG_COMMAND, command);
    if (command == PCD_TRANSCEIVE) rc522_set_bit(RC522_REG_BIT_FRAMING, 0x80);
    if (rc522_io_error) return 1;

    start = systick_get_tick();
    do {
        irq = rc522_read_reg(RC522_REG_COM_IRQ);
        if (rc522_io_error || (irq & (uint8_t)(wait_irq | 0x01U)) != 0) break;
    } while ((uint32_t)(systick_get_tick() - start) < RC522_TRANSCEIVE_TIMEOUT_MS);

    rc522_clear_bit(RC522_REG_BIT_FRAMING, 0x80);
    if (!rc522_io_error && (irq & wait_irq) != 0 &&
        (rc522_read_reg(RC522_REG_ERROR) & 0x1BU) == 0 && !rc522_io_error) {
        status = 0;
        if (recv_data != 0 && recv_len != 0) {
            uint8_t count = rc522_read_reg(RC522_REG_FIFO_LEVEL);
            if (count > capacity) {
                status = 1;
                *recv_len = 0;
            } else {
                *recv_len = count;
            }
            for (i = 0; status == 0 && i < count; i++) {
                recv_data[i] = rc522_read_reg(RC522_REG_FIFO_DATA);
                if (rc522_io_error) { status = 1; break; }
            }
        }
    }
    rc522_set_bit(RC522_REG_CONTROL, 0x80);
    (void)rc522_write_reg(RC522_REG_COMMAND, PCD_IDLE);
    return rc522_io_error ? 1 : status;
}

static uint8_t rc522_request(uint8_t req_mode, uint8_t *tag_type)
{
    uint8_t status;
    uint16_t len = 2;
    (void)rc522_write_reg(RC522_REG_BIT_FRAMING, 0x07);
    tag_type[0] = req_mode;
    status = rc522_to_card(PCD_TRANSCEIVE, tag_type, 1, tag_type, &len);
    if (rc522_io_error || status != 0 || len != 0x02) return 1;
    return 0;
}

static uint8_t rc522_anticoll(uint8_t *ser_num)
{
    uint8_t status;
    uint8_t i;
    uint8_t check = 0;
    uint16_t len = 5;
    ser_num[0] = PICC_ANTICOLL;
    ser_num[1] = 0x20;
    (void)rc522_write_reg(RC522_REG_BIT_FRAMING, 0x00);
    status = rc522_to_card(PCD_TRANSCEIVE, ser_num, 2, ser_num, &len);
    if (rc522_io_error || status != 0 || len != 5) return 1;
    for (i = 0; i < 4; i++) check ^= ser_num[i];
    return (check == ser_num[4]) ? 0 : 1;
}

void rc522_init(void)
{
    spi_parameter_struct spi_init_struct;
    rcu_periph_clock_enable(RC522_RCU_GPIO);
    rcu_periph_clock_enable(RC522_RCU_SPI);
    gpio_af_set(GPIOA, GPIO_AF_5, RC522_SCK_PIN | RC522_MOSI_PIN);
    gpio_mode_set(GPIOA, GPIO_MODE_AF, GPIO_PUPD_NONE, RC522_SCK_PIN | RC522_MOSI_PIN);
    gpio_output_options_set(GPIOA, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, RC522_SCK_PIN | RC522_MOSI_PIN);
    gpio_af_set(GPIOA, GPIO_AF_5, RC522_MISO_PIN);
    gpio_mode_set(GPIOA, GPIO_MODE_AF, GPIO_PUPD_NONE, RC522_MISO_PIN);
    gpio_mode_set(GPIOA, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, RC522_CS_PIN | RC522_RST_PIN);
    gpio_output_options_set(GPIOA, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, RC522_CS_PIN | RC522_RST_PIN);
    gpio_bit_set(GPIOA, RC522_CS_PIN | RC522_RST_PIN);
    spi_struct_para_init(&spi_init_struct);
    spi_init_struct.trans_mode = SPI_TRANSMODE_FULLDUPLEX;
    spi_init_struct.device_mode = SPI_MASTER;
    spi_init_struct.frame_size = SPI_FRAMESIZE_8BIT;
    spi_init_struct.clock_polarity_phase = SPI_CK_PL_LOW_PH_1EDGE;
    spi_init_struct.nss = SPI_NSS_SOFT;
    spi_init_struct.prescale = SPI_PSC_256;
    spi_init_struct.endian = SPI_ENDIAN_MSB;
    spi_init(RC522_SPI, &spi_init_struct);
    spi_enable(RC522_SPI);
    rc522_io_error = 0;
    rc522_reset();
}

uint8_t rc522_get_version(void)
{
    uint8_t version;
    rc522_io_error = 0;
    version = rc522_read_reg(RC522_REG_VERSION);
    return rc522_io_error ? 0 : version;
}

uint8_t rc522_read_reg_dbg(uint8_t addr)
{
    uint8_t value;
    rc522_io_error = 0;
    value = rc522_read_reg(addr);
    return rc522_io_error ? 0 : value;
}

uint8_t rc522_read_card_id(uint8_t *id)
{
    uint8_t status;
    uint8_t tag_type[2] = {0, 0};
    if (id == 0) return 1;
    rc522_io_error = 0;
    status = rc522_request(PICC_REQALL, tag_type);
    if (rc522_io_error || status != 0) return 1;
    status = rc522_anticoll(id);
    if (rc522_io_error || status != 0) return 1;
    return 0;
}
