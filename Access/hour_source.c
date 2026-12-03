#include "main.h"
#include "hour_source.h"
#include "veh_config.h"

#ifndef VEH_PC_TEST
#include "adc.h"
#endif

#define MS_PER_MINUTE 60000u

uint8_t clock_hour   = CLOCK_START_HOUR;
uint8_t clock_minute = CLOCK_START_MINUTE;
uint8_t adc_hour     = 0;

static uint32_t last_tick_ms;     /* ultima vez que se actualizo el reloj */
static uint32_t pending_ms;       /* milisegundos "de reloj" que aun no completan un minuto */
#if CLOCK_USE_POT
static uint32_t last_pot_ms;
static uint8_t  last_pot_hour;
#endif

void clock_set(uint8_t hour, uint8_t minute)
{
    clock_hour   = hour % 24;
    clock_minute = minute % 60;
    pending_ms   = 0;
}

void clock_init(void)
{
    clock_set(CLOCK_START_HOUR, CLOCK_START_MINUTE);
    last_tick_ms = HAL_GetTick();
#if CLOCK_USE_POT
    last_pot_ms   = last_tick_ms;
    last_pot_hour = hour_read_adc();
#endif
}

uint8_t clock_update(void)
{
    uint32_t now     = HAL_GetTick();
    uint32_t elapsed = now - last_tick_ms;
    last_tick_ms = now;

    /* Tiempo real transcurrido x velocidad = tiempo de reloj */
    pending_ms += elapsed * (uint32_t)CLOCK_SPEED;
    while (pending_ms >= MS_PER_MINUTE) {
        pending_ms -= MS_PER_MINUTE;
        if (++clock_minute >= 60) {
            clock_minute = 0;
            clock_hour = (uint8_t)((clock_hour + 1) % 24);
        }
    }

#if CLOCK_USE_POT
    if (now - last_pot_ms >= POT_READ_MS) {
        last_pot_ms = now;
        uint8_t pot = hour_read_adc();
        if (pot != last_pot_hour) {          /* solo si se movio la perilla */
            last_pot_hour = pot;
            clock_set(pot, 0);
        }
    }
#endif
    return clock_hour;
}

uint8_t hour_from_raw(uint16_t raw)
{
    return (uint8_t)((uint32_t)raw * 24 / 4096);
}

#ifndef VEH_PC_TEST
uint8_t hour_read_adc(void)
{
    HAL_ADC_Start(&hadc1);
    if (HAL_ADC_PollForConversion(&hadc1, 1) == HAL_OK) {
        adc_hour = hour_from_raw((uint16_t)HAL_ADC_GetValue(&hadc1));
    }
    HAL_ADC_Stop(&hadc1);
    return adc_hour;
}
#endif
