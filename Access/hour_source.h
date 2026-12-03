#ifndef HOUR_SOURCE_H
#define HOUR_SOURCE_H

#include "veh_types.h"

/* Reloj por software: arranca en CLOCK_START_HOUR:CLOCK_START_MINUTE y avanza
   CLOCK_SPEED veces mas rapido que el tiempo real. Si CLOCK_USE_POT = 1,
   al mover el potenciometro la hora salta a la que marca y sigue avanzando. */

extern uint8_t clock_hour;     /* 0-23 */
extern uint8_t clock_minute;   /* 0-59 */
extern uint8_t adc_hour;       /* ultima hora leida del potenciometro */

void    clock_init(void);
uint8_t clock_update(void);                         /* avanza el reloj; devuelve la hora */
void    clock_set(uint8_t hour, uint8_t minute);    /* fija la hora (pruebas o ajuste) */

uint8_t hour_from_raw(uint16_t raw);   /* 0-4095 -> 0-23 */
uint8_t hour_read_adc(void);           /* lee el potenciometro (PA1) */

#endif
