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

/* Reloj por software (Access/hour_source.c) */
#ifndef CLOCK_START_HOUR
#define CLOCK_START_HOUR         8     /* hora al encender o dar reset (0-23) */
#endif
#ifndef CLOCK_START_MINUTE
#define CLOCK_START_MINUTE       0     /* minuto al encender (0-59) */
#endif
#ifndef CLOCK_SPEED
#define CLOCK_SPEED              1     /* 1 = tiempo real; 60 = 1 hora por cada minuto real; 360 = dia en 4 min */
#endif
#ifndef CLOCK_USE_POT
#define CLOCK_USE_POT            0     /* 1 = mover el potenciometro (PA1) tambien ajusta la hora */
#endif
#define POT_READ_MS              100   /* cada cuanto se lee el potenciometro si CLOCK_USE_POT = 1 */

/* Lector RFID RC522 */
#define TAG_POLL_MS              100   /* cada cuanto se busca tarjeta */
#define TAG_GONE_POLLS           3     /* lecturas seguidas sin tarjeta (3 x 100 ms) para darla por retirada */
#define TAG_FIELD_SETTLE_MS      5     /* espera tras encender la antena para que la tarjeta arranque */
#define RC522_RETRY_MS           2000  /* si el lector deja de contestar, se reinicia cada este tiempo */

/* Dato grabado en la tarjeta (MIFARE Classic 1K) */
#define CARD_DATA_BLOCK          4     /* sector 1, bloque 0: libre para datos */
#define CARD_TYPE_RESIDENT       'R'
#define CARD_TYPE_VISITOR        'V'

/* Terminal (USART2) */
#define TERM_BAUD                115200

#endif
