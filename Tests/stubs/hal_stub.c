#include "main.h"

GPIO_TypeDef fake_gpioa = { 0 }, fake_gpiob = { 1 };
uint32_t fake_tick = 0;
static uint16_t in_level[2]  = { 0xFFFF, 0xFFFF };   /* pull-up: todo en 1 al inicio */
static uint16_t out_level[2] = { 0, 0 };

uint32_t HAL_GetTick(void) { return fake_tick; }

GPIO_PinState HAL_GPIO_ReadPin(GPIO_TypeDef *port, uint16_t pin)
{
    return (in_level[port->id] & pin) ? GPIO_PIN_SET : GPIO_PIN_RESET;
}

void HAL_GPIO_WritePin(GPIO_TypeDef *port, uint16_t pin, GPIO_PinState state)
{
    if (state) out_level[port->id] |= pin; else out_level[port->id] &= (uint16_t)~pin;
}

void fake_set_input(GPIO_TypeDef *port, uint16_t pin, bool high)
{
    if (high) in_level[port->id] |= pin; else in_level[port->id] &= (uint16_t)~pin;
}

bool fake_get_output(GPIO_TypeDef *port, uint16_t pin)
{
    return (out_level[port->id] & pin) != 0;
}
