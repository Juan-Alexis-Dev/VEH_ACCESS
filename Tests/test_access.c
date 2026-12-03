/* Prueba de las reglas de acceso (Access/access.c + lockout.c) */
#include <stdio.h>
#include "main.h"
#include "access.h"
#include "lockout.h"
#include "veh_config.h"

/* variables de otros modulos que access.c lee */
uint16_t tag_read_count, btn_delivery_count, btn_emergency_count;
user_type_t tag_user_type;
bool tag_in_field;
bool vehicle_present;
barrier_state_t barrier_state;
uint8_t hour_read_adc(void) { return 0; }

static int fails = 0, total = 0;
#define CHECK(c) do { total++; if (!(c)) { fails++; printf("FALLA linea %d: %s\n", __LINE__, #c); } } while (0)

int main(void)
{
    for (uint8_t h = 0; h < 24; h++) {
        CHECK(access_is_allowed(USER_RESIDENT, h));
        CHECK(access_is_allowed(USER_EMERGENCY, h));
        CHECK(access_is_allowed(USER_VISITOR, h)  == (h >= 7 && h <= 21));
        CHECK(access_is_allowed(USER_DELIVERY, h) == (h >= 8 && h <= 17));
        CHECK(!access_is_allowed(USER_NONE, h));
    }

    lockout_init();
    access_decide(USER_VISITOR, 23, 0);
    CHECK(access_result == ACCESS_REJECTED && reject_reason == REASON_OUT_OF_HOURS && reject_count == 1);
    access_decide(USER_VISITOR, 10, 0);
    CHECK(access_result == ACCESS_AUTHORIZED && reject_count == 0);   /* un exito reinicia */

    access_decide(USER_NONE, 10, 1000);
    access_decide(USER_NONE, 10, 2000);
    CHECK(!is_locked_out);
    access_decide(USER_DELIVERY, 20, 3000);                           /* 3er rechazo */
    CHECK(is_locked_out);
    access_decide(USER_DELIVERY, 10, 4000);
    CHECK(access_result == ACCESS_REJECTED && reject_reason == REASON_LOCKED);
    access_decide(USER_EMERGENCY, 10, 5000);
    CHECK(access_result == ACCESS_AUTHORIZED);
    lockout_update(3000 + LOCKOUT_MS - 1);
    CHECK(is_locked_out);
    lockout_update(3000 + LOCKOUT_MS);
    CHECK(!is_locked_out);

    printf("test_access: %d pruebas, %d fallidas -> %s\n", total, fails, fails ? "REVISAR" : "TODO OK");
    return fails != 0;
}
