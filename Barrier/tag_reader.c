#include <string.h>
#include "main.h"
#include "tag_reader.h"
#include "rc522.h"
#include "veh_config.h"
#include "terminal.h"      /* LUISA: card_req, card_req_count */

bool        rc522_found    = false;
uint8_t     rc522_version  = 0;
uint16_t    rc522_reinit_count = 0;
tag_id_t    current_tag    = { {0}, 0 };
user_type_t tag_user_type  = USER_NONE;
uint16_t    tag_read_count = 0;
bool        tag_in_field   = false;

card_req_t  card_write_mode       = CARD_REQ_NONE;
bool        card_write_ok         = false;
uint16_t    card_write_done_count = 0;

static const uint8_t key_default[6] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };

static tag_id_t tag_last_id;      /* ultima tarjeta vista en el lector */
static uint8_t  miss_polls;       /* lecturas seguidas sin tarjeta */
static uint32_t tag_last_poll_ms;
static uint32_t field_on_ms;      /* cuando se encendio la antena */
static bool     field_on;
static uint32_t last_retry_ms;

static bool version_ok(uint8_t v)
{
    return v != 0x00 && v != 0xFF;
}

static void reader_start(void)
{
    rc522_version = rc522_init();
    rc522_found   = version_ok(rc522_version);
    rc522_antenna(false);           /* la antena solo se enciende para cada lectura */
    field_on = false;
}
static uint16_t last_req_count;

void tag_reader_init(void)
{
    reader_start();
    last_retry_ms  = HAL_GetTick();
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

/* Lee el tipo grabado. Devuelve false si la lectura fallo (tarjeta movida, mal apoyada) */
static bool card_read_type(const uint8_t uid[4], user_type_t *type)
{
    uint8_t data[CARD_BLOCK_SIZE];
    if (rc522_auth(CARD_DATA_BLOCK, key_default, uid) != RC522_OK) return false;
    if (rc522_read(CARD_DATA_BLOCK, data) != RC522_OK)             return false;
    *type = card_decode(data);
    return true;
}

/* Una lectura completa con la antena ya encendida */
static void poll_once(uint32_t now)
{
    (void)now;

    /* Revisa que el lector siga contestando */
    uint8_t v = rc522_read_version();
    if (!version_ok(v)) {
        rc522_version = v;
        rc522_found   = false;
        tag_in_field  = false;
        return;
    }

    uint8_t uid[4];
    if (rc522_request() != RC522_OK || rc522_anticoll(uid) != RC522_OK || rc522_select(uid) != RC522_OK) {
        if (miss_polls < TAG_GONE_POLLS) {
            miss_polls++;
        } else {
            tag_in_field = false;                  /* la tarjeta ya se retiro */
        }
        return;
    }
    miss_polls = 0;

    tag_id_t tag = { {0}, 4 };
    memcpy(tag.id, uid, 4);

    if (card_write_mode != CARD_REQ_NONE) {        /* modo grabar */
        card_write_ok = card_write(uid, card_write_mode);
        rc522_halt();
        current_tag     = tag;
        card_write_mode = CARD_REQ_NONE;
        card_write_done_count++;
        tag_last_id  = tag;                        /* sigue en el lector: no cuenta como acceso */
        tag_in_field = true;
        return;
    }

    bool same = tag_in_field && tag.len == tag_last_id.len &&
                memcmp(tag.id, tag_last_id.id, tag.len) == 0;
    if (same) {
        rc522_halt();
        return;                                    /* sigue la misma tarjeta encima: ya se conto */
    }

    user_type_t type = USER_NONE;
    bool ok = card_read_type(uid, &type);
    rc522_halt();
    if (!ok) {
        return;                                    /* lectura incompleta: se reintenta en 100 ms */
    }

    tag_in_field   = true;
    tag_last_id    = tag;
    current_tag    = tag;
    tag_user_type  = type;
    tag_read_count++;
}

/* Cada TAG_POLL_MS: enciende la antena, espera a que la tarjeta arranque,
   lee y vuelve a apagar la antena. Al quedarse sin energia, la tarjeta
   vuelve a su estado inicial y contesta otra vez en la siguiente lectura. */
void tag_read(void)
{
    uint32_t now = HAL_GetTick();

    /* Peticion nueva de la terminal: entrar o salir del modo grabar */
    if (card_req_count != last_req_count) {
        last_req_count  = card_req_count;
        card_write_mode = card_req;
    }

    if (!rc522_found) {                            /* lector perdido: reintentar */
        if (now - last_retry_ms >= RC522_RETRY_MS) {
            last_retry_ms = now;
            reader_start();
            rc522_reinit_count++;
        }
        return;
    }

    if (!field_on) {
        if (now - tag_last_poll_ms >= TAG_POLL_MS) {
            tag_last_poll_ms = now;
            rc522_antenna(true);
            field_on    = true;
            field_on_ms = now;
        }
        return;
    }

    if (now - field_on_ms < TAG_FIELD_SETTLE_MS) {
        return;
    }

    poll_once(now);
    rc522_antenna(false);
    field_on = false;
}
