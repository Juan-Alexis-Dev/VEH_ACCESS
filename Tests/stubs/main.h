/* main.h falso para compilar los modulos en la PC (sin HAL) */
#ifndef MAIN_H_STUB
#define MAIN_H_STUB

#include <stdint.h>
#include <stdbool.h>

typedef struct { int id; } GPIO_TypeDef;
extern GPIO_TypeDef fake_gpioa, fake_gpiob;
#define GPIOA (&fake_gpioa)
#define GPIOB (&fake_gpiob)

typedef enum { GPIO_PIN_RESET = 0, GPIO_PIN_SET } GPIO_PinState;

#define RC522_NSS_Pin           (1u << 4)
#define RC522_NSS_GPIO_Port     GPIOA
#define PRESENCE_SW_Pin         (1u << 8)
#define PRESENCE_SW_GPIO_Port   GPIOA
#define LED_GREEN_Pin           (1u << 0)
#define LED_GREEN_GPIO_Port     GPIOB
#define LED_RED_Pin             (1u << 1)
#define LED_RED_GPIO_Port       GPIOB
#define LED_YELLOW_Pin          (1u << 10)
#define LED_YELLOW_GPIO_Port    GPIOB
#define BUZZER_Pin              (1u << 11)
#define BUZZER_GPIO_Port        GPIOB
#define BTN_DELIVERY_Pin        (1u << 12)
#define BTN_DELIVERY_GPIO_Port  GPIOB
#define RC522_RST_Pin           (1u << 13)
#define RC522_RST_GPIO_Port     GPIOB
#define BTN_EMERGENCY_Pin       (1u << 14)
#define BTN_EMERGENCY_GPIO_Port GPIOB

uint32_t      HAL_GetTick(void);
GPIO_PinState HAL_GPIO_ReadPin(GPIO_TypeDef *port, uint16_t pin);
void          HAL_GPIO_WritePin(GPIO_TypeDef *port, uint16_t pin, GPIO_PinState state);

/* Control desde las pruebas */
extern uint32_t fake_tick;
void fake_set_input(GPIO_TypeDef *port, uint16_t pin, bool high);
bool fake_get_output(GPIO_TypeDef *port, uint16_t pin);

#endif
