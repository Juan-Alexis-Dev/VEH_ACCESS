#ifndef BARRIER_H
#define BARRIER_H

#include "veh_types.h"

extern barrier_state_t barrier_state;
extern uint32_t barrier_open_time_ms;   /* cuanto lleva abierta */
extern bool     close_pending;          /* cuenta de 15 s corriendo */
extern uint32_t vehicle_left_time_ms;   /* cuando se solto el microinterruptor */

void barrier_init(void);
void barrier_update(void);

#endif
