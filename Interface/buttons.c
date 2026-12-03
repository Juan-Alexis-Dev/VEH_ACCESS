#include "main.h"
#include "buttons.h"
#include "veh_config.h"

uint16_t btn_delivery_count  = 0;
uint16_t btn_emergency_count = 0;
bool     btn_delivery_at_boot  = false;
bool     btn_emergency_at_boot = false;

typedef struct {
    GPIO_TypeDef *port;
    uint16_t      pin;
    bool          raw;        /* ultimo nivel leido (true = presionado) */
    bool          pressed;    /* nivel aceptado tras el antirrebote */
    uint32_t      edge_ms;
    uint16_t     *count;
} button_t;

static button_t buttons[2] = {
    { BTN_DELIVERY_GPIO_Port,  BTN_DELIVERY_Pin,  false, false, 0, &btn_delivery_count  },
    { BTN_EMERGENCY_GPIO_Port, BTN_EMERGENCY_Pin, false, false, 0, &btn_emergency_count },
};

static bool sample(const button_t *b)
{
    return HAL_GPIO_ReadPin(b->port, b->pin) == GPIO_PIN_RESET;
}

void btn_init(void)
{
    for (int i = 0; i < 2; i++) {
        buttons[i].raw     = sample(&buttons[i]);
        buttons[i].pressed = buttons[i].raw;   /* si arranca presionado no cuenta */
        buttons[i].edge_ms = HAL_GetTick();
    }
    btn_delivery_at_boot  = buttons[0].raw;   /* se guarda al inicio del arranque */
    btn_emergency_at_boot = buttons[1].raw;
}

void btn_read(void)
{
    uint32_t now = HAL_GetTick();

    for (int i = 0; i < 2; i++) {
        button_t *b = &buttons[i];
        bool raw = sample(b);

        if (raw != b->raw) {
            b->raw = raw;
            b->edge_ms = now;
        } else if (raw != b->pressed && (now - b->edge_ms) >= BTN_DEBOUNCE_MS) {
            b->pressed = raw;
            if (raw) {
                (*b->count)++;                 /* cuenta al presionar, no al soltar */
            }
        }
    }
}
