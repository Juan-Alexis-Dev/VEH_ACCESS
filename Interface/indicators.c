#include "main.h"
#include "indicators.h"
#include "veh_config.h"
#include "access.h"
#include "lockout.h"
#include "barrier.h"
#include "presence.h"
#include "tag_reader.h"

static uint16_t last_decision_count;
static bool     last_locked;
static uint32_t reject_until_ms;
static uint32_t buzzer_until_ms;
static uint16_t last_write_count;
static uint32_t write_ok_until_ms;
static uint32_t write_err_until_ms;
static uint32_t boot_ms;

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
    last_write_count = card_write_done_count;
    boot_ms = HAL_GetTick();
    reject_until_ms = buzzer_until_ms = write_ok_until_ms = write_err_until_ms = boot_ms;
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

    if (card_write_done_count != last_write_count) {
        last_write_count = card_write_done_count;
        if (card_write_ok) write_ok_until_ms  = now + 2000;
        else               write_err_until_ms = now + 2000;
    }

    /* Avisos especiales: tienen prioridad sobre el estado normal */
    bool special = true;
    bool g = false, r = false, y = false;
    if (!rc522_found && now - boot_ms < 3000) {
        g = r = y = blink_fast;                  /* RC522 no contesta */
    } else if (card_write_mode != CARD_REQ_NONE) {
        g = blink_slow;  y = !blink_slow;        /* esperando tarjeta para grabar */
    } else if (before(now, write_ok_until_ms)) {
        g = true;                                /* tarjeta grabada */
    } else if (before(now, write_err_until_ms)) {
        r = blink_fast;                          /* error al grabar */
    } else {
        special = false;
    }
    if (special) {
        pin(LED_GREEN_GPIO_Port,  LED_GREEN_Pin,  g);
        pin(LED_RED_GPIO_Port,    LED_RED_Pin,    r);
        pin(LED_YELLOW_GPIO_Port, LED_YELLOW_Pin, y);
        pin(BUZZER_GPIO_Port,     BUZZER_Pin,     false);
        return;
    }
    bool closed     = (barrier_state == BARRIER_CLOSED);
    bool rejecting  = before(now, reject_until_ms);

    pin(LED_GREEN_GPIO_Port,  LED_GREEN_Pin,  !closed);
    pin(LED_RED_GPIO_Port,    LED_RED_Pin,    closed && (rejecting ? blink_fast : true));
    pin(LED_YELLOW_GPIO_Port, LED_YELLOW_Pin, is_locked_out ? blink_slow
                                              : (closed && vehicle_present));
    pin(BUZZER_GPIO_Port,     BUZZER_Pin,     before(now, buzzer_until_ms));
}
