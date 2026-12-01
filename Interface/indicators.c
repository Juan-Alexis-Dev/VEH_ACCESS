#include "main.h"
#include "indicators.h"
#include "veh_config.h"
#include "access.h"
#include "lockout.h"
#include "barrier.h"
#include "presence.h"

static uint16_t last_decision_count;
static bool     last_locked;
static uint32_t reject_until_ms;
static uint32_t buzzer_until_ms;

static void pin(GPIO_TypeDef *port, uint16_t p, bool on)
{
    HAL_GPIO_WritePin(port, p, on ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

/* true si 'now' aun no llega a 'until' (funciona aunque HAL_GetTick de la vuelta) */
static bool before(uint32_t now, uint32_t until)
{
    return (int32_t)(until - now) > 0;
}

void ind_init(void)
{
    last_decision_count = access_decision_count;
    last_locked = is_locked_out;
    reject_until_ms = buzzer_until_ms = HAL_GetTick();
    ind_update();
}

void ind_update(void)
{
    uint32_t now = HAL_GetTick();

    if (access_decision_count != last_decision_count) {
        last_decision_count = access_decision_count;
        if (access_result == ACCESS_REJECTED) {
            reject_until_ms = now + REJECT_LED_MS;
            buzzer_until_ms = now + REJECT_BUZZER_MS;
        }
    }
    if (is_locked_out && !last_locked) {
        buzzer_until_ms = now + LOCKOUT_ALARM_MS;
    }
    last_locked = is_locked_out;

    bool blink_fast = (now / 250) % 2;
    bool blink_slow = (now / 500) % 2;
    bool closed     = (barrier_state == BARRIER_CLOSED);
    bool rejecting  = before(now, reject_until_ms);

    pin(LED_GREEN_GPIO_Port,  LED_GREEN_Pin,  !closed);
    pin(LED_RED_GPIO_Port,    LED_RED_Pin,    closed && (rejecting ? blink_fast : true));
    pin(LED_YELLOW_GPIO_Port, LED_YELLOW_Pin, is_locked_out ? blink_slow
                                              : (closed && vehicle_present));
    pin(BUZZER_GPIO_Port,     BUZZER_Pin,     before(now, buzzer_until_ms));
}
