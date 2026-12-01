#ifndef VEH_TYPES_H
#define VEH_TYPES_H

#include <stdint.h>
#include <stdbool.h>

#define TAG_ID_MAX_LEN   10   /* UID del RC522: 4, 7 o 10 bytes */

/* UID de la tarjeta leida por el RC522 */
typedef struct {
    uint8_t id[TAG_ID_MAX_LEN];
    uint8_t len;
} tag_id_t;

typedef enum {
    USER_NONE,         /* tarjeta sin grabar o desconocida */
    USER_RESIDENT,     /* tarjeta grabada como residente */
    USER_VISITOR,      /* tarjeta grabada como visitante */
    USER_DELIVERY,     /* boton de repartidor */
    USER_EMERGENCY     /* boton de emergencia */
} user_type_t;

typedef enum {
    ACCESS_PENDING,
    ACCESS_AUTHORIZED,
    ACCESS_REJECTED
} access_result_t;

/* Motivo del ultimo rechazo (para el mensaje de la terminal) */
typedef enum {
    REASON_NONE,
    REASON_UNKNOWN_CARD,   /* tarjeta sin tipo valido */
    REASON_OUT_OF_HOURS,   /* fuera de horario */
    REASON_LOCKED          /* bloqueo por 3 rechazos */
} reject_reason_t;

typedef enum {
    BARRIER_CLOSED,
    BARRIER_OPEN
} barrier_state_t;

#endif
