#ifndef TAG_READER_H
#define TAG_READER_H

#include "veh_types.h"
#include "card_format.h"

extern bool        rc522_found;      /* el RC522 contesto al arrancar */
extern uint8_t     rc522_version;    /* VersionReg (se revisa en cada lectura) */
extern uint16_t    rc522_reinit_count; /* veces que se tuvo que reiniciar el lector */
extern tag_id_t    current_tag;      /* UID de la ultima tarjeta */
extern user_type_t tag_user_type;    /* tipo grabado en esa tarjeta (USER_NONE = sin grabar) */
extern uint16_t    tag_read_count;   /* +1 cada vez que se acerca una tarjeta */
extern bool        tag_in_field;     /* hay una tarjeta sobre el lector ahora mismo */

/* Resultado del modo grabar (lo pide la terminal con card_req / card_req_count) */
extern card_req_t  card_write_mode;      /* lo que se esta esperando grabar */
extern bool        card_write_ok;
extern uint16_t    card_write_done_count;/* +1 cada vez que se termina un grabado */

void tag_reader_init(void);
void tag_read(void);

#endif
