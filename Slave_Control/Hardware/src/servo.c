#include "servo.h"
#include "main.h"

/* TIM3_CH2 on PA7, 50Hz: PSC=71, ARR=19999 */
/* 0deg=500(0.5ms), 180deg=2500(2.5ms) */

#define TIM3_PSC     71
#define TIM3_ARR     19999
#define SERVO_MIN    500
#define SERVO_MAX    2500

static TIM_HandleTypeDef htim_servo;

void Servo_Init(void)
{
    __HAL_RCC_TIM3_CLK_ENABLE();
    __HAL_RCC_GPIOA_CLK_ENABLE();

			GPIO_InitTypeDef GPIO_InitStruct = {0};
			GPIO_InitStruct.Pin       = GPIO_PIN_7;
			GPIO_InitStruct.Mode      = GPIO_MODE_AF_PP;
			GPIO_InitStruct.Speed     = GPIO_SPEED_FREQ_LOW;
			HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

			htim_servo.Instance               = TIM3;
			htim_servo.Init.Prescaler         = TIM3_PSC;
			htim_servo.Init.CounterMode       = TIM_COUNTERMODE_UP;
			htim_servo.Init.Period            = TIM3_ARR;
			htim_servo.Init.ClockDivision     = TIM_CLOCKDIVISION_DIV1;
			htim_servo.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
			HAL_TIM_PWM_Init(&htim_servo);

			TIM_OC_InitTypeDef sConfigOC = {0};
			sConfigOC.OCMode     = TIM_OCMODE_PWM1;
			sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
			sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
			sConfigOC.Pulse      = SERVO_MIN + (SERVO_MAX - SERVO_MIN) / 2; /* 90 deg */
			HAL_TIM_PWM_ConfigChannel(&htim_servo, &sConfigOC, TIM_CHANNEL_2);

			HAL_TIM_PWM_Start(&htim_servo, TIM_CHANNEL_2);
}

void Servo_SetAngle(uint16_t angle)
{
    if (angle > 180) angle = 180;
    uint16_t ccr = SERVO_MIN + (uint16_t)((uint32_t)(SERVO_MAX - SERVO_MIN) * angle / 180);
    __HAL_TIM_SET_COMPARE(&htim_servo, TIM_CHANNEL_2, ccr);
}
