#include "main.h"
#include "spi.h"
#include "rc522.h"

/* Registros */
#define REG_COMMAND     0x01
#define REG_COM_IEN     0x02
#define REG_COM_IRQ     0x04
#define REG_DIV_IRQ     0x05
#define REG_ERROR       0x06
#define REG_STATUS2     0x08
#define REG_FIFO_DATA   0x09
#define REG_FIFO_LEVEL  0x0A
#define REG_CONTROL     0x0C
#define REG_BIT_FRAMING 0x0D
#define REG_MODE        0x11
#define REG_TX_CONTROL  0x14
#define REG_TX_ASK      0x15
#define REG_CRC_H       0x21
#define REG_CRC_L       0x22
#define REG_T_MODE      0x2A
#define REG_T_PRESCALER 0x2B
#define REG_T_RELOAD_H  0x2C
#define REG_T_RELOAD_L  0x2D
#define REG_VERSION     0x37

/* Comandos del RC522 */
#define CMD_IDLE        0x00
#define CMD_CALC_CRC    0x03
#define CMD_TRANSCEIVE  0x0C
#define CMD_AUTHENT     0x0E
#define CMD_SOFT_RESET  0x0F

/* Comandos de la tarjeta (PICC) */
#define PICC_REQA       0x26   /* solo tarjetas nuevas; una en HALT espera a que la retiren */
#define PICC_ANTICOLL   0x93
#define PICC_AUTH_A     0x60
#define PICC_READ       0x30
#define PICC_WRITE      0xA0
#define PICC_HALT       0x50

#define STATUS2_CRYPTO1 0x08   /* MFCrypto1On */

#define WAIT_MAX_MS     30

static void nss(bool level)
{
    HAL_GPIO_WritePin(RC522_NSS_GPIO_Port, RC522_NSS_Pin, level ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

static void reg_write(uint8_t reg, uint8_t value)
{
    uint8_t tx[2] = { (uint8_t)((reg << 1) & 0x7E), value };
    nss(false);
    HAL_SPI_Transmit(&hspi1, tx, 2, 10);
    nss(true);
}

static uint8_t reg_read(uint8_t reg)
{
    uint8_t tx[2] = { (uint8_t)(((reg << 1) & 0x7E) | 0x80), 0x00 };
    uint8_t rx[2] = { 0 };
    nss(false);
    HAL_SPI_TransmitReceive(&hspi1, tx, rx, 2, 10);
    nss(true);
    return rx[1];
}

static void bits_set(uint8_t reg, uint8_t mask)   { reg_write(reg, reg_read(reg) | mask); }
static void bits_clear(uint8_t reg, uint8_t mask) { reg_write(reg, reg_read(reg) & (uint8_t)~mask); }

/* Envia datos a la tarjeta y recibe la respuesta. back_bits = bits recibidos */
static rc522_status_t transceive(uint8_t cmd, const uint8_t *send, uint8_t send_len,
                                 uint8_t *back, uint8_t back_max, uint16_t *back_bits)
{
    uint8_t irq_en   = (cmd == CMD_AUTHENT) ? 0x12 : 0x77;
    uint8_t wait_irq = (cmd == CMD_AUTHENT) ? 0x10 : 0x30;

    reg_write(REG_COMMAND, CMD_IDLE);         /* primero detiene lo anterior */
    reg_write(REG_COM_IEN, irq_en | 0x80);
    reg_write(REG_COM_IRQ, 0x7F);             /* borra banderas */
    reg_write(REG_FIFO_LEVEL, 0x80);          /* vacia FIFO */

    for (uint8_t i = 0; i < send_len; i++) {
        reg_write(REG_FIFO_DATA, send[i]);
    }
    reg_write(REG_COMMAND, cmd);
    if (cmd == CMD_TRANSCEIVE) {
        bits_set(REG_BIT_FRAMING, 0x80);      /* StartSend */
    }

    uint32_t start = HAL_GetTick();
    uint8_t n;
    do {
        n = reg_read(REG_COM_IRQ);
        if (HAL_GetTick() - start > WAIT_MAX_MS) {
            bits_clear(REG_BIT_FRAMING, 0x80);
            reg_write(REG_COMMAND, CMD_IDLE);
            return RC522_ERROR;
        }
    } while (!(n & 0x01) && !(n & wait_irq));  /* 0x01 = timeout interno (25 ms) */

    bits_clear(REG_BIT_FRAMING, 0x80);

    if (!(n & wait_irq)) {
        return RC522_NO_CARD;                 /* nadie contesto */
    }
    if (reg_read(REG_ERROR) & 0x1B) {         /* BufferOvfl, Collision, Parity, Protocol */
        return RC522_ERROR;
    }

    if (cmd == CMD_TRANSCEIVE && back != 0) {
        uint8_t len  = reg_read(REG_FIFO_LEVEL);
        uint8_t last = reg_read(REG_CONTROL) & 0x07;
        *back_bits = last ? (uint16_t)((len - 1) * 8 + last) : (uint16_t)(len * 8);
        if (len > back_max) {
            len = back_max;
        }
        for (uint8_t i = 0; i < len; i++) {
            back[i] = reg_read(REG_FIFO_DATA);
        }
    }
    return RC522_OK;
}

static void calc_crc(const uint8_t *data, uint8_t len, uint8_t out[2])
{
    reg_write(REG_COMMAND, CMD_IDLE);         /* el HALT deja el lector en Transceive */
    bits_clear(REG_DIV_IRQ, 0x04);
    reg_write(REG_FIFO_LEVEL, 0x80);
    for (uint8_t i = 0; i < len; i++) {
        reg_write(REG_FIFO_DATA, data[i]);
    }
    reg_write(REG_COMMAND, CMD_CALC_CRC);

    uint32_t start = HAL_GetTick();
    while (!(reg_read(REG_DIV_IRQ) & 0x04) && (HAL_GetTick() - start <= WAIT_MAX_MS)) {
    }
    reg_write(REG_COMMAND, CMD_IDLE);
    out[0] = reg_read(REG_CRC_L);
    out[1] = reg_read(REG_CRC_H);
}

uint8_t rc522_init(void)
{
    HAL_GPIO_WritePin(RC522_RST_GPIO_Port, RC522_RST_Pin, GPIO_PIN_RESET);
    HAL_Delay(2);                             /* solo al arrancar */
    HAL_GPIO_WritePin(RC522_RST_GPIO_Port, RC522_RST_Pin, GPIO_PIN_SET);
    HAL_Delay(50);

    reg_write(REG_COMMAND, CMD_SOFT_RESET);
    HAL_Delay(50);

    reg_write(REG_T_MODE, 0x80);              /* timer de 25 ms para esperar a la tarjeta */
    reg_write(REG_T_PRESCALER, 0xA9);
    reg_write(REG_T_RELOAD_H, 0x03);
    reg_write(REG_T_RELOAD_L, 0xE8);
    reg_write(REG_TX_ASK, 0x40);              /* modulacion 100% ASK */
    reg_write(REG_MODE, 0x3D);                /* CRC inicial 0x6363 */
    bits_set(REG_TX_CONTROL, 0x03);           /* enciende la antena */

    return reg_read(REG_VERSION);
}

rc522_status_t rc522_request(void)
{
    uint8_t cmd = PICC_REQA;
    uint8_t back[2];
    uint16_t bits = 0;

    reg_write(REG_COMMAND, CMD_IDLE);         /* cancela cualquier comando que se haya quedado */
    bits_clear(REG_STATUS2, STATUS2_CRYPTO1); /* apaga Crypto1 aunque la lectura anterior fallara */
    reg_write(REG_BIT_FRAMING, 0x07);         /* REQA usa 7 bits */
    rc522_status_t st = transceive(CMD_TRANSCEIVE, &cmd, 1, back, sizeof back, &bits);
    reg_write(REG_BIT_FRAMING, 0x00);
    if (st != RC522_OK) {
        return st;
    }
    return (bits == 16) ? RC522_OK : RC522_ERROR;
}

rc522_status_t rc522_anticoll(uint8_t uid[4])
{
    uint8_t cmd[2] = { PICC_ANTICOLL, 0x20 };
    uint8_t back[5];
    uint16_t bits = 0;

    reg_write(REG_BIT_FRAMING, 0x00);
    rc522_status_t st = transceive(CMD_TRANSCEIVE, cmd, 2, back, sizeof back, &bits);
    if (st != RC522_OK) {
        return st;
    }
    if (bits != 40 || (back[0] ^ back[1] ^ back[2] ^ back[3]) != back[4]) {
        return RC522_ERROR;                   /* BCC incorrecto */
    }
    for (uint8_t i = 0; i < 4; i++) {
        uid[i] = back[i];
    }
    return RC522_OK;
}

rc522_status_t rc522_select(const uint8_t uid[4])
{
    uint8_t buf[9] = { PICC_ANTICOLL, 0x70, uid[0], uid[1], uid[2], uid[3],
                       (uint8_t)(uid[0] ^ uid[1] ^ uid[2] ^ uid[3]) };
    uint8_t back[3];
    uint16_t bits = 0;

    calc_crc(buf, 7, &buf[7]);
    rc522_status_t st = transceive(CMD_TRANSCEIVE, buf, 9, back, sizeof back, &bits);
    if (st != RC522_OK) {
        return st;
    }
    return (bits == 24) ? RC522_OK : RC522_ERROR;   /* SAK + CRC */
}

rc522_status_t rc522_auth(uint8_t block, const uint8_t key[6], const uint8_t uid[4])
{
    uint8_t buf[12] = { PICC_AUTH_A, block };
    for (uint8_t i = 0; i < 6; i++) buf[2 + i] = key[i];
    for (uint8_t i = 0; i < 4; i++) buf[8 + i] = uid[i];

    rc522_status_t st = transceive(CMD_AUTHENT, buf, 12, 0, 0, 0);
    if (st != RC522_OK) {
        return st;
    }
    return (reg_read(REG_STATUS2) & STATUS2_CRYPTO1) ? RC522_OK : RC522_ERROR;   /* Crypto1 activo */
}

rc522_status_t rc522_read(uint8_t block, uint8_t data[16])
{
    uint8_t buf[4] = { PICC_READ, block };
    uint8_t back[18];
    uint16_t bits = 0;

    calc_crc(buf, 2, &buf[2]);
    rc522_status_t st = transceive(CMD_TRANSCEIVE, buf, 4, back, sizeof back, &bits);
    if (st != RC522_OK) {
        return st;
    }
    if (bits != 18 * 8) {
        return RC522_ERROR;
    }
    for (uint8_t i = 0; i < 16; i++) {
        data[i] = back[i];
    }
    return RC522_OK;
}

static bool is_ack(rc522_status_t st, const uint8_t *back, uint16_t bits)
{
    return st == RC522_OK && bits == 4 && (back[0] & 0x0F) == 0x0A;
}

rc522_status_t rc522_write(uint8_t block, const uint8_t data[16])
{
    uint8_t buf[18] = { PICC_WRITE, block };
    uint8_t back[2];
    uint16_t bits = 0;

    calc_crc(buf, 2, &buf[2]);
    rc522_status_t st = transceive(CMD_TRANSCEIVE, buf, 4, back, sizeof back, &bits);
    if (!is_ack(st, back, bits)) {
        return RC522_ERROR;
    }

    for (uint8_t i = 0; i < 16; i++) {
        buf[i] = data[i];
    }
    calc_crc(buf, 16, &buf[16]);
    st = transceive(CMD_TRANSCEIVE, buf, 18, back, sizeof back, &bits);
    return is_ack(st, back, bits) ? RC522_OK : RC522_ERROR;
}

void rc522_halt(void)
{
    uint8_t buf[4] = { PICC_HALT, 0x00 };
    uint8_t back[2];
    uint16_t bits = 0;

    calc_crc(buf, 2, &buf[2]);
    transceive(CMD_TRANSCEIVE, buf, 4, back, sizeof back, &bits);   /* no hay respuesta */
    reg_write(REG_COMMAND, CMD_IDLE);
    bits_clear(REG_STATUS2, STATUS2_CRYPTO1);                       /* apaga Crypto1 */
}

void rc522_antenna(bool on)
{
    if (on) {
        bits_set(REG_TX_CONTROL, 0x03);
    } else {
        bits_clear(REG_TX_CONTROL, 0x03);
    }
}

uint8_t rc522_read_version(void)
{
    return reg_read(REG_VERSION);
}