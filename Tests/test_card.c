/* Prueba del formato grabado en la tarjeta (Barrier/card_format.c) */
#include <stdio.h>
#include <string.h>
#include "card_format.h"

static int fails = 0, total = 0;
#define CHECK(c) do { total++; if (!(c)) { fails++; printf("FALLA linea %d: %s\n", __LINE__, #c); } } while (0)

int main(void)
{
    uint8_t b[CARD_BLOCK_SIZE];

    card_encode(USER_RESIDENT, b);
    CHECK(memcmp(b, "VEHR", 4) == 0);
    CHECK(card_decode(b) == USER_RESIDENT);

    card_encode(USER_VISITOR, b);
    CHECK(memcmp(b, "VEHV", 4) == 0);
    CHECK(card_decode(b) == USER_VISITOR);

    card_encode(USER_NONE, b);                       /* borrar */
    uint8_t zero[CARD_BLOCK_SIZE] = { 0 };
    CHECK(memcmp(b, zero, CARD_BLOCK_SIZE) == 0);
    CHECK(card_decode(b) == USER_NONE);

    card_encode(USER_DELIVERY, b);                   /* los botones no se graban */
    CHECK(card_decode(b) == USER_NONE);

    memcpy(b, "XEHR", 4);                            /* firma mala */
    CHECK(card_decode(b) == USER_NONE);
    memcpy(b, "VEHZ", 4);                            /* tipo desconocido */
    CHECK(card_decode(b) == USER_NONE);

    printf("test_card: %d pruebas, %d fallidas -> %s\n", total, fails, fails ? "REVISAR" : "TODO OK");
    return fails != 0;
}
