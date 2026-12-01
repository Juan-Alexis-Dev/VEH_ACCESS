#ifndef CARD_FORMAT_H
#define CARD_FORMAT_H

#include "veh_types.h"

#define CARD_BLOCK_SIZE 16

/* Lo que se graba en el bloque CARD_DATA_BLOCK de la tarjeta:
   byte 0-2 = 'V','E','H'   (firma del proyecto)
   byte 3   = 'R' residente / 'V' visitante
   byte 4-15 = 0 */
void        card_encode(user_type_t type, uint8_t block[CARD_BLOCK_SIZE]);  /* USER_NONE = borrar */
user_type_t card_decode(const uint8_t block[CARD_BLOCK_SIZE]);

/* Peticion de grabado (la hace la terminal, la atiende tag_reader) */
typedef enum {
    CARD_REQ_NONE,      /* sin grabado / cancelar */
    CARD_REQ_RESIDENT,
    CARD_REQ_VISITOR,
    CARD_REQ_ERASE
} card_req_t;

#endif
