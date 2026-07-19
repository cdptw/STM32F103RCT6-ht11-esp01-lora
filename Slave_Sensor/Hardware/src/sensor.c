#include "sensor.h"


#define SAMPLES         10
#define CO2_BASELINE    50    /* MQ2 ADC in clean air (adjust to your environment) */

/*
 * ADC1 is configured by CubeMX in 3-ch scan mode (CH4/CH5/CH6).
 * Each sensor reconfigures hadc1 for its own channel before reading,
 * following the same pattern as the Slave_lora reference project.
 * GPIO pins (analog + DO) are already initialized by CubeMX.
 */

/* ---- internal helper: read single ADC channel with averaging ---- */
static uint16_t ADC_ReadChannel(uint32_t channel)
{
    /* Reconfigure hadc1 for single channel (matching Slave_lora) */
    hadc1.Init.ScanConvMode       = ADC_SCAN_DISABLE;
    hadc1.Init.NbrOfConversion    = 1;
    hadc1.Init.ContinuousConvMode = ENABLE;
    HAL_ADC_Init(&hadc1);

    ADC_ChannelConfTypeDef sConfig = {0};
    sConfig.Channel      = channel;
    sConfig.Rank         = ADC_REGULAR_RANK_1;
    sConfig.SamplingTime = ADC_SAMPLETIME_55CYCLES_5;
    HAL_ADC_ConfigChannel(&hadc1, &sConfig);

    uint32_t sum = 0;
    for (int i = 0; i < SAMPLES; i++) {
        HAL_ADC_Start(&hadc1);
        HAL_ADC_PollForConversion(&hadc1, 10);
        sum += HAL_ADC_GetValue(&hadc1);
        HAL_ADC_Stop(&hadc1);
    }

    /* Restore scan mode as configured by CubeMX */
    hadc1.Init.ScanConvMode    = ADC_SCAN_ENABLE;
    hadc1.Init.NbrOfConversion = 3;
    HAL_ADC_Init(&hadc1);

    /* Reconfigure all 3 scan ranks */
    ADC_ChannelConfTypeDef sCfg = {0};
    sCfg.SamplingTime = ADC_SAMPLETIME_55CYCLES_5;

    sCfg.Channel = ADC_CHANNEL_4;
    sCfg.Rank    = ADC_REGULAR_RANK_1;
    HAL_ADC_ConfigChannel(&hadc1, &sCfg);
    sCfg.Channel = ADC_CHANNEL_5;
    sCfg.Rank    = ADC_REGULAR_RANK_2;
    HAL_ADC_ConfigChannel(&hadc1, &sCfg);
    sCfg.Channel = ADC_CHANNEL_6;
    sCfg.Rank    = ADC_REGULAR_RANK_3;
    HAL_ADC_ConfigChannel(&hadc1, &sCfg);

    return (uint16_t)(sum / SAMPLES);
}

/* ======================== Light Sensor ============================ */

uint16_t Light_Get_ADC(void)
{
    return ADC_ReadChannel(ADC_CHANNEL_4);
}

uint8_t Light_Get_Percent(void)
{
    uint16_t adc = Light_Get_ADC();
    if (adc >= 4095) return 0;
    return (uint8_t)(100 - (uint32_t)adc * 100 / 4095);
}

uint8_t Light_Get_DO(void)
{
    return (uint8_t)HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_3);
}

/* ===================== Soil Moisture Sensor ======================= */

uint16_t SoilMoisture_Get_ADC(void)
{
    return ADC_ReadChannel(ADC_CHANNEL_6);
}

uint8_t SoilMoisture_Get_Percent(void)
{
    uint16_t adc = SoilMoisture_Get_ADC();
    if (adc >= 4095) return 0;
    return (uint8_t)(100 - (uint32_t)adc * 100 / 4095);
}

uint8_t SoilMoisture_Get_DO(void)
{
    return (uint8_t)HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_2);
}

/* ======================== CO2 / MQ2 Sensor ======================== */

uint16_t CO2_Get_ADC(void)
{
    return ADC_ReadChannel(ADC_CHANNEL_5);
}

uint8_t CO2_Get_Percent(void)
{
    uint16_t adc = CO2_Get_ADC();
    if (adc <= CO2_BASELINE) return 0;
    return (uint8_t)((uint32_t)(adc - CO2_BASELINE) * 100 / (4095 - CO2_BASELINE));
}

uint8_t CO2_Get_DO(void)
{
    return (uint8_t)HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_1);
}
