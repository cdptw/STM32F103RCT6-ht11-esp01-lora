#include "dht11.h"

static void DHT11_SetOutput(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  GPIO_InitStruct.Pin = GPIO_PIN_9;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
}

static void DHT11_SetInput(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  GPIO_InitStruct.Pin = GPIO_PIN_9;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
}

static void DHT11_Start(void)
{
  DHT11_SetOutput();
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_9, GPIO_PIN_RESET);
  delay_ms(20);
}

static uint8_t DHT11_Check_Ack(void)
{
  uint8_t time = 0;
  DHT11_SetInput();

  while (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_9) == GPIO_PIN_SET && time < 100)
  {
    time++;
    delay_us(1);
  }
  if (time >= 100) return 1;

  time = 0;
  while (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_9) == GPIO_PIN_RESET && time < 100)
  {
    time++;
    delay_us(1);
  }
  if (time >= 100) return 1;

  time = 0;
  while (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_9) == GPIO_PIN_SET && time < 100)
  {
    time++;
    delay_us(1);
  }
  if (time >= 100) return 1;

  return 0;
}

static uint8_t DHT11_Read_Bit(void)
{
  uint8_t time = 0;
  uint8_t level = 0;

  while (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_9) == GPIO_PIN_RESET && time < 100)
  {
    time++;
    delay_us(1);
  }

  delay_us(35);

  if (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_9) == GPIO_PIN_SET)
    level = 1;
  else
    level = 0;

  time = 0;
  while (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_9) == GPIO_PIN_SET && time < 100)
  {
    time++;
    delay_us(1);
  }

  return level;
}

static uint8_t DHT11_Read_Byte(void)
{
  uint8_t i, dat = 0;
  for (i = 0; i < 8; i++)
  {
    dat <<= 1;
    dat |= DHT11_Read_Bit();
  }
  return dat;
}

uint8_t DHT11_Read(float *p_humidity, float *p_temperature)
{
  if (p_humidity == NULL || p_temperature == NULL)
    return 3;

  uint8_t humi_h, humi_l, temp_h, temp_l, crc, make_crc;

  DHT11_Start();

  if (DHT11_Check_Ack() != 0)
  {
    printf("DHT11: ack fail\r\n");
    return 1;
  }

  humi_h = DHT11_Read_Byte();
  humi_l = DHT11_Read_Byte();
  temp_h = DHT11_Read_Byte();
  temp_l = DHT11_Read_Byte();
  crc    = DHT11_Read_Byte();

  make_crc = humi_h + humi_l + temp_h + temp_l;
  if (make_crc == crc)
  {
    *p_humidity    = humi_h + (humi_l / 10.0f);
    *p_temperature = temp_h + (temp_l / 10.0f);
    printf("DHT11: %.1fC  %.1f%%\r\n", *p_temperature, *p_humidity);
    return 0;
  }
  else
  {
    printf("DHT11: CRC fail\r\n");
    return 2;
  }
}
