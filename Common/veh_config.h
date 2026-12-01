#ifndef VEH_CONFIG_H
#define VEH_CONFIG_H

/* Horarios (la hora final se excluye) */
#define VISITOR_START_HOUR       7     /* visitante: 7:00 a 21:59 */
#define VISITOR_END_HOUR         22
#define DELIVERY_START_HOUR      8     /* repartidor: 8:00 a 17:59 */
#define DELIVERY_END_HOUR        18

/* Barrera */
#define CLOSE_DELAY_MS           15000 /* baja 15 s despues de soltar el microinterruptor */

/* Rechazos y bloqueo */
#define MAX_CONSECUTIVE_REJECTS  3
#define LOCKOUT_MS               30000
#define LOCKOUT_ALARM_MS         5000
#define REJECT_LED_MS            2000
#define REJECT_BUZZER_MS         1000

/* Entradas */
#define PRESENCE_DEBOUNCE_MS     50
#define PRESENCE_ACTIVE_LEVEL    0     /* microinterruptor COM-G, NO-PA8 con pull-up: presionado = 0 */
#define BTN_DEBOUNCE_MS          50    /* botones de repartidor y emergencia */
#define HOUR_READ_MS             100   /* cada cuanto se lee el potenciometro */

/* Lector RFID RC522 */
#define TAG_POLL_MS              100   /* cada cuanto se busca tarjeta */
#define TAG_REPEAT_IGNORE_MS     2000  /* la misma tarjeta se ignora este tiempo */

/* Dato grabado en la tarjeta (MIFARE Classic 1K) */
#define CARD_DATA_BLOCK          4     /* sector 1, bloque 0: libre para datos */
#define CARD_TYPE_RESIDENT       'R'
#define CARD_TYPE_VISITOR        'V'

/* Terminal (USART2) */
#define TERM_BAUD                115200

#endif
