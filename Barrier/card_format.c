#include <string.h>
#include "card_format.h"
#include "veh_config.h"

void card_encode(user_type_t type, uint8_t block[CARD_BLOCK_SIZE])
{
    memset(block, 0, CARD_BLOCK_SIZE);
    if (type == USER_RESIDENT || type == USER_VISITOR) {
        block[0] = 'V';
        block[1] = 'E';
        block[2] = 'H';
        block[3] = (type == USER_RESIDENT) ? CARD_TYPE_RESIDENT : CARD_TYPE_VISITOR;
    }
}

user_type_t card_decode(const uint8_t block[CARD_BLOCK_SIZE])
{
    if (block[0] != 'V' || block[1] != 'E' || block[2] != 'H') {
        return USER_NONE;                 /* tarjeta sin grabar */
    }
    if (block[3] == CARD_TYPE_RESIDENT) {
        return USER_RESIDENT;
    }
    if (block[3] == CARD_TYPE_VISITOR) {
        return USER_VISITOR;
    }
    return USER_NONE;
}
