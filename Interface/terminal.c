#include <stdarg.h>
#include <stdio.h>
#include "main.h"
#include "terminal.h"
#include "veh_config.h"
#include "access.h"
#include "lockout.h"
#include "barrier.h"
#include "presence.h"
#include "tag_reader.h"
#include "buttons.h"
#include "hour_source.h"

#ifndef VEH_PC_TEST
#include "usart.h"
#endif

card_req_t card_req       = CARD_REQ_NONE;
uint16_t   card_req_count = 0;

static bool            last_present;
static barrier_state_t last_barrier;
static bool            last_close_pending;
static bool            last_locked;
static uint8_t         last_hour;
static uint16_t        last_tag_count;
static uint16_t        last_decision_count;
static uint16_t        last_write_count;
static uint16_t        last_delivery_count;
static uint16_t        last_emergency_count;
static uint32_t        last_countdown_s;

/* ---------- salida ---------- */

void term_printf(const char *fmt, ...)
{
    char buf[128];
    va_list args;
    va_start(args, fmt);
    int n = vsnprintf(buf, sizeof buf, fmt, args);
    va_end(args);
    if (n < 0) return;
    if (n > (int)sizeof buf - 1) n = sizeof buf - 1;
#ifdef VEH_PC_TEST
    fputs(buf, stdout);
#else
    HAL_UART_Transmit(&huart2, (uint8_t *)buf, (uint16_t)n, 50);
#endif
}

const char *term_user_name(user_type_t type)
{
    switch (type) {
    case USER_RESIDENT:  return "RESIDENTE";
    case USER_VISITOR:   return "VISITANTE";
    case USER_DELIVERY:  return "REPARTIDOR";
    case USER_EMERGENCY: return "EMERGENCIA";
    default:             return "SIN GRABAR";
    }
}

const char *term_reason_text(reject_reason_t reason, user_type_t type)
{
    switch (reason) {
    case REASON_UNKNOWN_CARD: return "tarjeta sin grabar";
    case REASON_LOCKED:       return "bloqueo activo por 3 rechazos";
    case REASON_OUT_OF_HOURS:
        return (type == USER_VISITOR) ? "fuera de horario (visitantes 7:00-21:59)"
                                      : "fuera de horario (repartidores 8:00-17:59)";
    default:                  return "";
    }
}

static void print_uid(const tag_id_t *tag)
{
    for (uint8_t i = 0; i < tag->len; i++) {
        term_printf("%02X", tag->id[i]);
    }
}

static void print_help(void)
{
    term_printf("\r\n=== VEH - control de acceso vehicular ===\r\n");
    term_printf("Lector RC522: %s (version 0x%02X)\r\n",
                rc522_found ? "OK" : "NO RESPONDE - revisa cables", rc522_version);
    term_printf("Hora: %u:%02u (reloj x%u)\r\n", clock_hour, clock_minute, (unsigned)CLOCK_SPEED);
    term_printf("Teclas: r = grabar RESIDENTE, v = grabar VISITANTE,\r\n");
    term_printf("        b = borrar tarjeta, x = cancelar, h = esta ayuda\r\n\r\n");
}

/* ---------- entrada (teclas) ---------- */

static int term_getc(void)
{
#ifdef VEH_PC_TEST
    return -1;
#else
    if (__HAL_UART_GET_FLAG(&huart2, UART_FLAG_ORE)) {
        __HAL_UART_CLEAR_OREFLAG(&huart2);
    }
    if (__HAL_UART_GET_FLAG(&huart2, UART_FLAG_RXNE)) {
        return (int)(huart2.Instance->DR & 0xFF);
    }
    return -1;
#endif
}

static void request(card_req_t req)
{
    card_req = req;
    card_req_count++;
}

static void handle_key(int c)
{
    switch (c) {
    case 'r': case 'R':
        request(CARD_REQ_RESIDENT);
        term_printf("[GRABAR] Acerca la tarjeta para guardarla como RESIDENTE (x = cancelar)\r\n");
        break;
    case 'v': case 'V':
        request(CARD_REQ_VISITOR);
        term_printf("[GRABAR] Acerca la tarjeta para guardarla como VISITANTE (x = cancelar)\r\n");
        break;
    case 'b': case 'B':
        request(CARD_REQ_ERASE);
        term_printf("[GRABAR] Acerca la tarjeta para BORRARLA (x = cancelar)\r\n");
        break;
    case 'x': case 'X':
        request(CARD_REQ_NONE);
        term_printf("[GRABAR] Cancelado\r\n");
        break;
    case 'h': case 'H': case '?':
        print_help();
        break;
    default:
        break;                              /* Enter y otras teclas se ignoran */
    }
}

/* ---------- eventos ---------- */

void term_init(void)
{
    last_present         = vehicle_present;
    last_barrier         = barrier_state;
    last_close_pending   = close_pending;
    last_locked          = is_locked_out;
    last_hour            = reference_hour;
    last_tag_count       = tag_read_count;
    last_decision_count  = access_decision_count;
    last_write_count     = card_write_done_count;
    last_delivery_count  = btn_delivery_count;
    last_emergency_count = btn_emergency_count;
    print_help();

    /* Grabar tarjetas sin terminal: mantener un boton presionado al encender o dar reset */
    if (btn_delivery_at_boot) {
        handle_key('r');                    /* boton REPARTIDOR -> tarjeta RESIDENTE */
    } else if (btn_emergency_at_boot) {
        handle_key('v');                    /* boton EMERGENCIA -> tarjeta VISITANTE */
    }
    term_printf("Barrera CERRADA. En espera de un auto.\r\n");
}

void term_update(void)
{
    int c = term_getc();
    if (c >= 0) {
        handle_key(c);
    }

    if (reference_hour != last_hour) {
        last_hour = reference_hour;
        term_printf("Hora: %u:%02u\r\n", clock_hour, clock_minute);
    }

    if (vehicle_present != last_present) {
        last_present = vehicle_present;
        if (vehicle_present && barrier_state == BARRIER_CLOSED) {
            term_printf("Auto detectado. Pase su tarjeta o presione REPARTIDOR / EMERGENCIA.\r\n");
        } else if (!vehicle_present && barrier_state == BARRIER_CLOSED) {
            term_printf("El auto se retiro sin entrar. En espera.\r\n");
        }
    }

    /* Si hubo decision en esta vuelta, la tarjeta o el boton no se ignoraron */
    bool decided = (access_decision_count != last_decision_count);

    if (tag_read_count != last_tag_count) {
        last_tag_count = tag_read_count;
        term_printf("Tarjeta ");
        print_uid(&current_tag);
        term_printf(": %s", term_user_name(tag_user_type));
        if (decided) {
            /* el resultado se imprime abajo */
        } else if (barrier_state != BARRIER_CLOSED) {
            term_printf(" (ignorada: la barrera ya esta abierta)");
        } else if (!vehicle_present) {
            term_printf(" (ignorada: no hay auto en el microinterruptor)");
        }
        term_printf("\r\n");
    }

    bool new_delivery  = (btn_delivery_count  != last_delivery_count);
    bool new_emergency = (btn_emergency_count != last_emergency_count);
    last_delivery_count  = btn_delivery_count;
    last_emergency_count = btn_emergency_count;
    if ((new_delivery || new_emergency) && !decided && (barrier_state != BARRIER_CLOSED || !vehicle_present)) {
        term_printf("Boton %s ignorado: %s\r\n", new_emergency ? "EMERGENCIA" : "REPARTIDOR",
                    barrier_state != BARRIER_CLOSED ? "la barrera ya esta abierta"
                                                    : "no hay auto en el microinterruptor");
    }

    if (access_decision_count != last_decision_count) {
        last_decision_count = access_decision_count;
        if (access_result == ACCESS_AUTHORIZED) {
            term_printf(">> ACCESO AUTORIZADO: %s (hora %u:00)\r\n",
                        term_user_name(user_type), reference_hour);
        } else {
            term_printf(">> ACCESO RECHAZADO: %s - %s (hora %u:00)\r\n",
                        term_user_name(user_type),
                        term_reason_text(reject_reason, user_type), reference_hour);
        }
    }

    if (is_locked_out != last_locked) {
        last_locked = is_locked_out;
        if (is_locked_out) {
            term_printf("!! BLOQUEO de %u s por %u rechazos seguidos\r\n",
                        LOCKOUT_MS / 1000, MAX_CONSECUTIVE_REJECTS);
        } else {
            term_printf("Fin del bloqueo\r\n");
        }
    }

    if (barrier_state != last_barrier) {
        last_barrier = barrier_state;
        term_printf(barrier_state == BARRIER_OPEN ? "Barrera ABIERTA. Avance.\r\n"
                                                  : "Barrera CERRADA. En espera de un auto.\r\n");
    }

    if (close_pending != last_close_pending) {
        last_close_pending = close_pending;
        if (close_pending) {
            term_printf("Microinterruptor libre: la barrera baja en %u s\r\n", CLOSE_DELAY_MS / 1000);
            last_countdown_s = CLOSE_DELAY_MS / 1000;
        } else if (barrier_state == BARRIER_OPEN) {
            term_printf("Auto otra vez sobre el microinterruptor: se cancela el cierre\r\n");
        }
    }
    uint32_t elapsed = HAL_GetTick() - vehicle_left_time_ms;
    if (close_pending && elapsed < CLOSE_DELAY_MS) {
        uint32_t left_s = (CLOSE_DELAY_MS - elapsed + 999) / 1000;
        if (left_s < last_countdown_s && left_s % 5 == 0 && left_s > 0) {
            last_countdown_s = left_s;
            term_printf("  ... baja en %lu s\r\n", (unsigned long)left_s);
        }
    }

    if (card_write_done_count != last_write_count) {
        last_write_count = card_write_done_count;
        term_printf("[GRABAR] Tarjeta ");
        print_uid(&current_tag);
        if (card_write_ok) {
            term_printf(" lista. Retirala y vuelve a acercarla para comprobar.\r\n");
        } else {
            term_printf(": ERROR. Mantenla quieta sobre el lector y repite (debe ser MIFARE Classic 1K).\r\n");
        }
    }
}
