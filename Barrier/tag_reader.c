#include <string.h>
#include "main.h"
#include "tag_reader.h"
#include "rc522.h"
#include "veh_config.h"
#include "terminal.h"      /* LUISA: card_req, card_req_count */

bool        rc522_found    = false;
uint8_t     rc522_version  = 0;
tag_id_t    current_tag    = { {0}, 0 };
user_type_t tag_user_type  = USER_NONE;
uint16_t    tag_read_count = 0;

card_req_t  card_write_mode       = CARD_REQ_NONE;
bool        card_write_ok         = false;
uint16_t    card_write_done_count = 0;

static const uint8_t key_default[6] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };

static tag_id_t tag_last_id;
static uint32_t tag_last_ms;
static uint32_t tag_last_poll_ms;
static uint16_t last_req_count;

void tag_reader_init(void)
{
    rc522_version = rc522_init();
    rc522_found   = (rc522_version != 0x00 && rc522_version != 0xFF);
    last_req_count = card_req_count;
}

/* Graba el tipo pedido en el bloque de datos y lo vuelve a leer para comprobar */
static bool card_write(const uint8_t uid[4], card_req_t req)
{
    uint8_t data[CARD_BLOCK_SIZE];
    uint8_t check[CARD_BLOCK_SIZE];
    user_type_t type = (req == CARD_REQ_RESIDENT) ? USER_RESIDENT :
                       (req == CARD_REQ_VISITOR)  ? USER_VISITOR  : USER_NONE;

    card_encode(type, data);
    if (rc522_auth(CARD_DATA_BLOCK, key_default, uid) != RC522_OK) return false;
    if (rc522_write(CARD_DATA_BLOCK, data) != RC522_OK)             return false;
    if (rc522_read(CARD_DATA_BLOCK, check) != RC522_OK)             return false;
    return memcmp(data, check, CARD_BLOCK_SIZE) == 0;
}

static user_type_t card_read_type(const uint8_t uid[4])
{
    uint8_t data[CARD_BLOCK_SIZE];
    if (rc522_auth(CARD_DATA_BLOCK, key_default, uid) != RC522_OK) return USER_NONE;
    if (rc522_read(CARD_DATA_BLOCK, data) != RC522_OK)             return USER_NONE;
    return card_decode(data);
}

void tag_read(void)
{
    uint32_t now = HAL_GetTick();

    /* Peticion nueva de la terminal: entrar o salir del modo grabar */
    if (card_req_count != last_req_count) {
        last_req_count  = card_req_count;
        card_write_mode = card_req;
    }

    if (!rc522_found || (now - tag_last_poll_ms) < TAG_POLL_MS) {
        return;
    }
    tag_last_poll_ms = now;

    uint8_t uid[4];
    if (rc522_request() != RC522_OK)  return;      /* no hay tarjeta */
    if (rc522_anticoll(uid) != RC522_OK) return;
    if (rc522_select(uid) != RC522_OK)   return;

    tag_id_t tag = { {0}, 4 };
    memcpy(tag.id, uid, 4);

    if (card_write_mode != CARD_REQ_NONE) {        /* modo grabar */
        card_write_ok = card_write(uid, card_write_mode);
        rc522_halt();
        current_tag     = tag;
        card_write_mode = CARD_REQ_NONE;
        card_write_done_count++;
        tag_last_id = tag;                         /* que no se lea como acceso enseguida */
        tag_last_ms = now;
        return;
    }

    bool same = (tag.len == tag_last_id.len && memcmp(tag.id, tag_last_id.id, tag.len) == 0);
    if (same && (now - tag_last_ms) < TAG_REPEAT_IGNORE_MS) {
        rc522_halt();
        return;                                    /* la misma tarjeta otra vez: se ignora */
    }

    user_type_t type = card_read_type(uid);
    rc522_halt();

    tag_last_id    = tag;
    tag_last_ms    = now;
    current_tag    = tag;
    tag_user_type  = type;
    tag_read_count++;
}
