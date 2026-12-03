#include "main.h"
#include "access.h"
#include "lockout.h"
#include "hour_source.h"
#include "veh_config.h"
#include "tag_reader.h"    /* IVAN:  tag_read_count, tag_user_type */
#include "presence.h"      /* IVAN:  vehicle_present */
#include "barrier.h"       /* IVAN:  barrier_state */
#include "buttons.h"       /* LUISA: btn_delivery_count, btn_emergency_count */

uint8_t         reference_hour        = 0;
user_type_t     user_type             = USER_NONE;
access_result_t access_result         = ACCESS_PENDING;
reject_reason_t reject_reason         = REASON_NONE;
uint16_t        access_decision_count = 0;

static uint16_t last_tag_count;
static uint16_t last_delivery_count;
static uint16_t last_emergency_count;
static bool     last_vehicle_present;

/* Residente y emergencia: siempre. Visitante 7-22, repartidor 8-18 (fin excluido) */
bool access_is_allowed(user_type_t type, uint8_t hour)
{
    switch (type) {
    case USER_RESIDENT:
    case USER_EMERGENCY:
        return true;
    case USER_VISITOR:
        return hour >= VISITOR_START_HOUR && hour < VISITOR_END_HOUR;
    case USER_DELIVERY:
        return hour >= DELIVERY_START_HOUR && hour < DELIVERY_END_HOUR;
    default:
        return false;
    }
}

void access_decide(user_type_t type, uint8_t hour, uint32_t now_ms)
{
    user_type = type;

    if (type == USER_NONE) {
        reject_reason = REASON_UNKNOWN_CARD;
    } else if (is_locked_out && type != USER_RESIDENT && type != USER_EMERGENCY) {
        reject_reason = REASON_LOCKED;      /* en bloqueo solo pasan residente y emergencia */
    } else if (!access_is_allowed(type, hour)) {
        reject_reason = REASON_OUT_OF_HOURS;
    } else {
        reject_reason = REASON_NONE;
    }

    if (reject_reason == REASON_NONE) {
        access_result = ACCESS_AUTHORIZED;
        lockout_on_success();
    } else {
        access_result = ACCESS_REJECTED;
        lockout_on_reject(now_ms);
    }
    access_decision_count++;
}

void access_init(void)
{
    lockout_init();
    clock_init();
    reference_hour       = clock_hour;
    last_tag_count       = tag_read_count;
    last_delivery_count  = btn_delivery_count;
    last_emergency_count = btn_emergency_count;
    last_vehicle_present = vehicle_present;
}

void access_update(void)
{
    uint32_t now = HAL_GetTick();

    reference_hour = clock_update();
    lockout_update(now);

    /* Eventos nuevos (siempre se marcan como vistos) */
    bool new_tag       = (tag_read_count      != last_tag_count);
    bool new_delivery  = (btn_delivery_count  != last_delivery_count);
    bool new_emergency = (btn_emergency_count != last_emergency_count);
    last_tag_count       = tag_read_count;
    last_delivery_count  = btn_delivery_count;
    last_emergency_count = btn_emergency_count;

    /* Llega un auto y ya hay una tarjeta sobre el lector: cuenta como tarjeta nueva */
    bool car_arrived = vehicle_present && !last_vehicle_present;
    last_vehicle_present = vehicle_present;
    if (car_arrived && tag_in_field) {
        new_tag = true;
    }

    /* Solo se decide con la barrera cerrada y un auto sobre el microinterruptor */
    if (barrier_state != BARRIER_CLOSED || !vehicle_present) {
        return;
    }

    if (new_emergency) {
        access_decide(USER_EMERGENCY, reference_hour, now);
    } else if (new_delivery) {
        access_decide(USER_DELIVERY, reference_hour, now);
    } else if (new_tag) {
        access_decide(tag_user_type, reference_hour, now);
    }
}
