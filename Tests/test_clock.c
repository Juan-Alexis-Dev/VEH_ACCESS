/* Prueba del reloj por software (Access/hour_source.c).
   Se compila dos veces: sin potenciometro y con potenciometro (ver Makefile). */
#include <stdio.h>
#include "main.h"
#include "hour_source.h"
#include "veh_config.h"

static uint8_t pot_hour = 0;
uint8_t hour_read_adc(void) { return adc_hour = pot_hour; }

static int fails = 0, total = 0;
#define CHECK(c) do { total++; if (!(c)) { fails++; printf("FALLA linea %d: %s\n", __LINE__, #c); } } while (0)

static void run_ms(uint32_t ms)      /* avanza el tiempo en pasos de 5 ms, como el lazo principal */
{
    for (uint32_t t = 0; t < ms; t += 5) {
        fake_tick += 5;
        clock_update();
    }
}

int main(void)
{
    /* Compilado con CLOCK_START_HOUR=6, CLOCK_START_MINUTE=58, CLOCK_SPEED=60:
       1 s real = 1 minuto de reloj */
    clock_init();
    CHECK(clock_hour == 6 && clock_minute == 58);

    run_ms(990);
    CHECK(clock_hour == 6 && clock_minute == 58);          /* aun no pasa 1 minuto */
    run_ms(10);
    CHECK(clock_hour == 6 && clock_minute == 59);
    run_ms(1000);
    CHECK(clock_hour == 7 && clock_minute == 0);           /* cambio de hora */

    run_ms(60000);
    CHECK(clock_hour == 8 && clock_minute == 0);           /* 60 s reales = 1 hora */

    clock_set(23, 59);
    run_ms(1000);
    CHECK(clock_hour == 0 && clock_minute == 0);           /* 23:59 -> 0:00 */

    clock_set(25, 70);                                      /* valores fuera de rango se acotan */
    CHECK(clock_hour == 1 && clock_minute == 10);

    /* Vuelta del contador de HAL_GetTick (cada ~49 dias) */
    fake_tick = 0xFFFFFFFFu - 500;
    clock_update();                                         /* se sincroniza cerca del limite */
    clock_set(10, 0);
    run_ms(1000);                                           /* aqui HAL_GetTick da la vuelta a 0 */
    CHECK(clock_hour == 10 && clock_minute == 1);

#if CLOCK_USE_POT
    clock_set(10, 30);
    pot_hour = 22;                                          /* se mueve la perilla */
    run_ms(200);
    CHECK(clock_hour == 22 && clock_minute <= 1);
    run_ms(60000);
    CHECK(clock_hour == 23);                                /* sigue avanzando solo */
    run_ms(5000);
    CHECK(clock_hour == 23);                                /* perilla quieta: no vuelve a saltar */
#endif

    printf("test_clock%s: %d pruebas, %d fallidas -> %s\n", CLOCK_USE_POT ? " (con potenciometro)" : "",
           total, fails, fails ? "REVISAR" : "TODO OK");
    return fails != 0;
}
