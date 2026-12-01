#ifndef ACCESS_H
#define ACCESS_H

#include "veh_types.h"

extern uint8_t         reference_hour;        /* hora del potenciometro (0-23) */
extern user_type_t     user_type;             /* quien pidio acceso la ultima vez */
extern access_result_t access_result;         /* ultima decision */
extern reject_reason_t reject_reason;         /* motivo si fue rechazo */
extern uint16_t        access_decision_count; /* +1 en cada decision */

bool access_is_allowed(user_type_t type, uint8_t hour);                 /* reglas de horario */
void access_decide(user_type_t type, uint8_t hour, uint32_t now_ms);    /* decide y publica */

void access_init(void);
void access_update(void);

#endif
