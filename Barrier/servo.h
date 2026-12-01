#ifndef SERVO_H
#define SERVO_H

#include <stdint.h>

#define SERVO_US_CLOSED 1000   /* barrera cerrada */
#define SERVO_US_OPEN   2000   /* barrera abierta (~90°) */

void servo_init(void);
void servo_set_us(uint16_t us);

#endif