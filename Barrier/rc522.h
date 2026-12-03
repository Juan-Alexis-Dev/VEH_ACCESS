#ifndef RC522_H
#define RC522_H

#include <stdint.h>
#include <stdbool.h>

/* Driver minimo del MFRC522 por SPI1 (PA5 SCK, PA6 MISO, PA7 MOSI,
   PA4 = SDA/NSS, PB13 = RST). Solo tarjetas MIFARE Classic 1K (UID de 4 bytes). */

typedef enum {
    RC522_OK,
    RC522_NO_CARD,
    RC522_ERROR
} rc522_status_t;

uint8_t        rc522_init(void);                          /* devuelve VersionReg (0x91/0x92 = original) */
rc522_status_t rc522_request(void);                       /* hay tarjeta en el campo? (WUPA) */
rc522_status_t rc522_anticoll(uint8_t uid[4]);            /* lee el UID */
rc522_status_t rc522_select(const uint8_t uid[4]);
rc522_status_t rc522_auth(uint8_t block, const uint8_t key[6], const uint8_t uid[4]);
rc522_status_t rc522_read(uint8_t block, uint8_t data[16]);
rc522_status_t rc522_write(uint8_t block, const uint8_t data[16]);
void           rc522_halt(void);                          /* duerme la tarjeta y apaga el cifrado */
void           rc522_antenna(bool on);                    /* enciende o apaga el campo de la antena */
uint8_t        rc522_read_version(void);                  /* VersionReg: 0x00 o 0xFF = no contesta */

#endif
