#ifndef HOUR_SOURCE_H
#define HOUR_SOURCE_H

#include "veh_types.h"

extern uint8_t adc_hour;

uint8_t hour_from_raw(uint16_t raw);   /* 0-4095 -> 0-23 */
uint8_t hour_read_adc(void);           /* lee el potenciometro (PA1) */

#endif
