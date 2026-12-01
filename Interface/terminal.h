#ifndef TERMINAL_H
#define TERMINAL_H

#include "veh_types.h"
#include "card_format.h"

/* Mensajes por USART2 (PA2 TX, PA3 RX) a 115200 8N1, en lugar de la pantalla OLED.
   Teclas: r = grabar residente, v = grabar visitante, b = borrar, x = cancelar, h = ayuda */

extern card_req_t card_req;        /* que grabar en la siguiente tarjeta */
extern uint16_t   card_req_count;  /* +1 con cada peticion (la lee tag_reader) */

void term_init(void);
void term_update(void);
void term_printf(const char *fmt, ...);

/* Textos (tambien se usan en las pruebas) */
const char *term_user_name(user_type_t type);
const char *term_reason_text(reject_reason_t reason, user_type_t type);

#endif
