#include "main.h"
#include "barrier.h"
#include "access.h"        /* ALEXIS: access_result, access_decision_count */
#include "presence.h"
#include "servo.h"
#include "veh_config.h"    /* CLOSE_DELAY_MS */

barrier_state_t barrier_state = BARRIER_CLOSED;
uint32_t barrier_open_time_ms = 0;
bool     close_pending = false;
uint32_t vehicle_left_time_ms = 0;

static uint16_t last_decision_count = 0;
static uint32_t open_start_ms = 0;

static void barrier_open(uint32_t now)
{
    servo_set_us(SERVO_US_OPEN);
    barrier_state = BARRIER_OPEN;
    open_start_ms = now;
    barrier_open_time_ms = 0;
    close_pending = false;
}

static void barrier_close(void)
{
    servo_set_us(SERVO_US_CLOSED);
    barrier_state = BARRIER_CLOSED;
    barrier_open_time_ms = 0;
    close_pending = false;
}

void barrier_init(void)
{
    servo_init();                                  /* arranca cerrada */
    barrier_close();
    last_decision_count = access_decision_count;   /* ignora eventos viejos */
}

void barrier_update(void)
{
    uint32_t now = HAL_GetTick();

    bool new_decision = (access_decision_count != last_decision_count);
    last_decision_count = access_decision_count;

    if (barrier_state == BARRIER_CLOSED) {
        if (new_decision && access_result == ACCESS_AUTHORIZED) {
            barrier_open(now);
        }
        return;                                    /* rechazo: sigue cerrada */
    }

    /* BARRIER_OPEN */
    barrier_open_time_ms = now - open_start_ms;

    if (vehicle_present) {
        close_pending = false;                     /* el auto sigue ahi */
    } else if (!close_pending) {
        close_pending = true;                      /* se solto: empieza la cuenta */
        vehicle_left_time_ms = now;
    }

    if (close_pending && (now - vehicle_left_time_ms) >= CLOSE_DELAY_MS) {
        barrier_close();
    }
}
