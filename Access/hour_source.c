#include "hour_source.h"

#ifndef VEH_PC_TEST
#include "adc.h"
#endif

uint8_t adc_hour = 0;

uint8_t hour_from_raw(uint16_t raw)
{
    return (uint8_t)((uint32_t)raw * 24 / 4096);
}

#ifndef VEH_PC_TEST
uint8_t hour_read_adc(void)
{
    HAL_ADC_Start(&hadc1);
    if (HAL_ADC_PollForConversion(&hadc1, 1) == HAL_OK) {
        adc_hour = hour_from_raw((uint16_t)HAL_ADC_GetValue(&hadc1));
    }
    HAL_ADC_Stop(&hadc1);
    return adc_hour;
}
#endif
