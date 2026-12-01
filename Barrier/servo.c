#include "servo.h"
#include "main.h"

extern TIM_HandleTypeDef htim2;

void servo_init(void)
{
    HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_1);
    servo_set_us(SERVO_US_CLOSED);          /* arranca cerrado (033) */
}

void servo_set_us(uint16_t us)
{
    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, us);
}