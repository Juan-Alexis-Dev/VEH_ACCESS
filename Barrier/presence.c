#include "main.h"
#include "presence.h"
#include "veh_config.h"

/* Microinterruptor 3A 250VAC: COM -> G, NO -> PA8 (pull-up interno).
   Presionado (auto encima) = 0 V = PRESENCE_ACTIVE_LEVEL */

bool vehicle_present = false;
bool presence_raw = false;
uint32_t presence_edge_ms = 0;

static bool presence_sample(void)
{
    return (HAL_GPIO_ReadPin(PRESENCE_SW_GPIO_Port, PRESENCE_SW_Pin)
            == PRESENCE_ACTIVE_LEVEL);
}

void presence_init(void)
{
    presence_raw = presence_sample();
    vehicle_present = presence_raw;
    presence_edge_ms = HAL_GetTick();
}

void presence_read(void)
{
    bool raw = presence_sample();
    uint32_t now = HAL_GetTick();

    if (raw != presence_raw) {            /* cambio el nivel: reinicia la cuenta */
        presence_raw = raw;
        presence_edge_ms = now;
    } else if (raw != vehicle_present &&
               (now - presence_edge_ms) >= PRESENCE_DEBOUNCE_MS) {
        vehicle_present = raw;            /* estable 50 ms: se acepta */
    }
}
