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
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "fill_light.h"
#include "pump.h"
#include "servo.h"
#include "modbus.h"
#include "lora_mwcc68d.h"
#include "lora_mwcc68d_uart.h"
#include <string.h>
#include "modbus_master.h"
/* USER CODE END Includes */


/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */


/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define MY_MODBUS_ID 3
#define GATEWAY_LORA_ADDR LORA_REMOTE_ADDR

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
static uint8_t coils[COIL_ACTUATOR_COUNT];
static uint16_t holding_regs[COIL_ACTUATOR_COUNT];
uint8_t g_local_led;
static uint8_t last_pump_state= 0;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
void Test_mood(void)
{

	while(1)
	{
		FillLight_On();
		HAL_Delay(2000);
		FillLight_Off();
		HAL_Delay(2000);
		
		Pump_On();
		HAL_Delay(2000);
		Pump_Off();
		HAL_Delay(2000);
		
		Servo_SetAngle(0);
		HAL_Delay(1500);
		
		Servo_SetAngle(90);
		HAL_Delay(1500);
		
		
		Servo_SetAngle(180);
		HAL_Delay(1500);
		
		
		Servo_SetAngle(0);
		HAL_Delay(1500);
		
	}
}

//��LORA���յ�ԭʼ�ַ���
static int16_t extract_modbus_frame(uint8_t *raw, uint8_t *bin_out)
{
    char *s = strchr((char *)raw, '$');
    char *e = strchr((char *)raw, '#');
    if (!s || !e || e <= s + 1) return -1;
    return modbus_hex_to_bin((uint8_t *)(s + 1), (uint16_t)(e - s - 1), bin_out);
}

//����modbus��Ӧ
static void send_modbus_response(uint16_t dest_addr, uint8_t *resp, uint16_t len)
{
    uint8_t hex[MODBUS_MAX_ADU * 2];
    uint8_t wrap[MODBUS_MAX_ADU * 2 + 3];
    uint8_t lora_pkg[RECV_BUFFER_SIZE];

    uint16_t hex_len = modbus_bin_to_hex(resp, len, hex);
    wrap[0] = '$';
    memcpy(wrap + 1, hex, hex_len);
    wrap[1 + hex_len] = '#';

    uint16_t pkg_len = lora_mwcc68d_make_pkg(lora_pkg, RECV_BUFFER_SIZE,
                                             LORA_CHANNEL, dest_addr, wrap);
    if (pkg_len > 0) {
        lora_mwcc68d_uart_send_at_cmd(lora_pkg, pkg_len, 1000);
    }
}

/* Apply coil/register values to physical outputs */
static void apply_outputs(void)
{
    /* LED indicator on PC13 (active low) */
    if (coils[COIL_ACTUATOR_LED]) {
        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_RESET);
    } else {
        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_SET);
    }
    g_local_led = coils[COIL_ACTUATOR_LED];

    /* Relay on PB9 (active high) */
    if (coils[COIL_ACTUATOR_RELAY]) {
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_9, GPIO_PIN_SET);
    } else {
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_9, GPIO_PIN_RESET);
    }

    /* Fill light LED on PA8 */
    FillLight_Set(coils[COIL_ACTUATOR_FILL_LIGHT]);

    /* Servo vent: PA7 PWM */
    Servo_SetAngle(holding_regs[REG_ACTUATOR_SERVO]);

    /* Water pump: PA6 GPIO */
    if (coils[COIL_ACTUATOR_PUMP] != last_pump_state) {
        last_pump_state = coils[COIL_ACTUATOR_PUMP];
        Pump_Set(coils[COIL_ACTUATOR_PUMP]);
    }

    /* Sync readback registers */
    holding_regs[REG_ACTUATOR_LED_RD]   = coils[COIL_ACTUATOR_LED];
    holding_regs[REG_ACTUATOR_RELAY_RD] = coils[COIL_ACTUATOR_RELAY];
}

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
  /* USER CODE BEGIN 1 */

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
  MX_TIM3_Init();
  MX_USART1_UART_Init();
  MX_USART3_UART_Init();
  /* USER CODE BEGIN 2 */
	Servo_Init();
	Pump_Init();
	FillLight_Init();
	
	lora_mwcc68d_uart_init();

	/* Init outputs to safe state */
	coils[COIL_ACTUATOR_LED]        = 0;
	coils[COIL_ACTUATOR_RELAY]      = 0;
	coils[COIL_ACTUATOR_FILL_LIGHT] = 0;
	coils[COIL_ACTUATOR_PUMP]       = 0;
	holding_regs[REG_ACTUATOR_SERVO] = 0;
	apply_outputs();
		
		
//	Test_mood();

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
		uint8_t raw[RECV_BUFFER_SIZE]; // LoRaԭʼ���ݻ�����

        // ����Ƿ��յ�������LoRa���ݰ�
        if (lora_mwcc68d_get_pkg(raw, RECV_BUFFER_SIZE) == 0)
        {
            // ��ӡ���յ���LoRa����
//            printf("[LoRa] RX: %s\r\n", (char *)raw);

            uint8_t  mb_bin[MODBUS_MAX_ADU]; // Modbus������֡������
            // ���ַ�������ȡ��ת��Modbus֡
            int16_t  mb_len = extract_modbus_frame(raw, mb_bin);

            // ��ȡ�ɹ�
            if (mb_len > 0) 
					{
                uint8_t  resp[MODBUS_MAX_ADU];        // Ӧ��֡������
                uint16_t resp_len;                    // Ӧ��֡����

                // ==================== ���ģ�����Modbus�ӻ�ָ�� ====================
                resp_len = modbus_slave_process(
                    mb_bin, (uint16_t)mb_len,   // ���յ�ָ��
                    resp, MODBUS_MAX_ADU,       // Ӧ�����
                    MY_MODBUS_ID,               // ����Modbus��ַ
                    holding_regs, REG_ACTUATOR_COUNT, // ���ּĴ���
                    coils, COIL_ACTUATOR_COUNT);      // ��Ȧ

                // Ӧ����Ч
                if (resp_len > 0) 
							{
                    apply_outputs(); // ���µĿ���ֵ�����Ӳ��

                    // ���ڴ�ӡ��ǰִ����״̬
//                    printf("[Modbus] cmd: LED=%d Relay=%d FillLED=%d Servo=%d Pump=%d\r\n",
//                           coils[COIL_ACTUATOR_LED],
//                           coils[COIL_ACTUATOR_RELAY],
//                           coils[COIL_ACTUATOR_FILL_LIGHT],
//                           holding_regs[REG_ACTUATOR_SERVO],
//                           coils[COIL_ACTUATOR_PUMP]);

                    // ����Ӧ�������
                    send_modbus_response(GATEWAY_LORA_ADDR, resp, resp_len);
                }
            }
			 }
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
