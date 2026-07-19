/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "adc.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
#include <string.h>
#include "sensor.h"
#include "dht11.h"
#include "lora_mwcc68d_uart.h"
#include "lora_mwcc68d.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
extern uint32_t temp_count;
float tempperature,humidity;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
  /* USER CODE BEGIN 1 */
	uint16_t light_adc;
	uint8_t  light_percent;
	uint8_t  light_do;

	uint16_t soil_adc;
	uint8_t  soil_percent;
	uint8_t  soil_do;

	uint16_t co2_adc;
	uint8_t  co2_percent;
	uint8_t  co2_do;

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_ADC1_Init();
  MX_TIM2_Init();
  MX_TIM5_Init();
  MX_USART1_UART_Init();
  MX_USART3_UART_Init();
  /* USER CODE BEGIN 2 */
	printf("Sensor Tesr\r\n");
	HAL_TIM_Base_Start_IT(&htim2);
	lora_mwcc68d_uart_init();
	lora_mwcc68d_test();
	
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
		if(temp_count >= 2000)
		{
			temp_count = 0;
			DHT11_Read(&humidity,&tempperature);
		}
//		/* ============= 1. 读取光照传感器 ============= */
//		light_adc     = Light_Get_ADC();        // ADC原始值(0~4095)
//		light_percent = Light_Get_Percent();    // 百分比(0~100)
//		light_do      = Light_Get_DO();         // 数字开关量(0/1)

//		/* ============= 2. 读取土壤湿度 ============= */
//		soil_adc      = SoilMoisture_Get_ADC();
//		soil_percent  = SoilMoisture_Get_Percent();
//		soil_do       = SoilMoisture_Get_DO();

//		/* ============= 3. 读取CO2/MQ2 ============= */
//		co2_adc       = CO2_Get_ADC();
//		co2_percent    = CO2_Get_Percent();
//		co2_do        = CO2_Get_DO();

//		/* ============= 打印查看============= */
//		printf("Light: ADC=%4d, %%=%3d, DO=%d\r\n", light_adc, light_percent, light_do);
//		printf("Soil : ADC=%4d, %%=%3d, DO=%d\r\n", soil_adc, soil_percent, soil_do);
//		printf("CO2  : ADC=%4d, %%=%3d, DO=%d\r\n", co2_adc, co2_percent, co2_do);
//		printf("------------------------------------\r\n");

//		/* 延时，避免读太快 */
//		HAL_Delay(1000);



	  static uint32_t last_send = 0;
    if(HAL_GetTick() - last_send >= 3000)
		{
		
			last_send = HAL_GetTick();
			light_percent = Light_Get_Percent(); 
			soil_percent  = SoilMoisture_Get_Percent();
			co2_percent    = CO2_Get_Percent();
			
			int t_int = (int)tempperature;
			int t_dec = (int)((tempperature - t_int)*10);
			if(t_dec < 0) t_dec = -t_dec;
			
			int h_int = (int)humidity;
			int h_dec = (int)((humidity - h_int)*10);
			if(h_dec < 0) h_dec = -h_dec;
			
			char msg[100];
			sprintf(msg,"$SS,T:%d.%d,H:%d.%d,L:%d,S:%d,C:%d#",t_int,t_dec,h_int,h_dec,light_percent,soil_percent,co2_percent);
			
			uint8_t pkg[128];
			uint16_t len = lora_mwcc68d_make_pkg(pkg,sizeof(pkg),LORA_CHANNEL,LORA_REMOTE_ADDR,(uint8_t *)msg);
			
			lora_mwcc68d_uart_send_at_cmd(pkg,len,1000);
			
			printf("LORA TX:%s\r\n",msg);
		}
		
		HAL_Delay(100);
		
		

  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_ADC;
  PeriphClkInit.AdcClockSelection = RCC_ADCPCLK2_DIV6;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
