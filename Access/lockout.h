#ifndef LOCKOUT_H
#define LOCKOUT_H

#include "veh_types.h"

extern uint8_t  reject_count;
extern bool     is_locked_out;
extern uint32_t lockout_start_ms;

void lockout_init(void);
bool lockout_on_reject(uint32_t now_ms);   /* true si el bloqueo acaba de iniciar */
void lockout_on_success(void);
void lockout_update(uint32_t now_ms);      /* termina el bloqueo tras LOCKOUT_MS */

#endif
