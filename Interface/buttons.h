#ifndef BUTTONS_H
#define BUTTONS_H

#include <stdint.h>
#include <stdbool.h>

/* Botones de entrada sin tarjeta: PB8 repartidor, PB14 emergencia.
   Una pata al pin, la otra a G (pull-up interno: presionado = 0). */

extern uint16_t btn_delivery_count;    /* +1 por cada vez que se presiona */
extern uint16_t btn_emergency_count;
extern bool     btn_delivery_at_boot;   /* el boton estaba presionado al encender / reset */
extern bool     btn_emergency_at_boot;

void btn_init(void);
void btn_read(void);

#endif
