#include "dht11.h"



void DHT11_SetOutput(void)
{

  GPIO_InitTypeDef GPIO_InitStruct = {0};


  GPIO_InitStruct.Pin = GPIO_PIN_9;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
    
}

void DHT11_SetInput(void)
{

  GPIO_InitTypeDef GPIO_InitStruct = {0};


  GPIO_InitStruct.Pin = GPIO_PIN_9;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
    
}


void DHT11_Start(void)
{
    DHT11_SetOutput();
    
    HAL_GPIO_WritePin(GPIOB,GPIO_PIN_9,GPIO_PIN_RESET);
    
    delay_ms(20);
}

uint8_t DHT11_Check_Ack()
{
    
    uint8_t time = 0;
    DHT11_SetInput();
    
    while(HAL_GPIO_ReadPin(GPIOB,GPIO_PIN_9) == GPIO_PIN_SET && time < 100)
    {
        time++;
        delay_us(1);
    }
    
    if(time >= 100)
    {
        return 1;
    }
    
    time = 0;
    while(HAL_GPIO_ReadPin(GPIOB,GPIO_PIN_9) == GPIO_PIN_RESET && time < 100)
    {
        time++;
        delay_us(1);
    }
    
    if(time >= 100)
    {
        return 1;
    }
    
    
    time = 0;
    while(HAL_GPIO_ReadPin(GPIOB,GPIO_PIN_9) == GPIO_PIN_SET && time < 100)
    {
        time++;
        delay_us(1);
    }
    
    if(time >= 100)
    {
        return 1;
    }
    
    time = 0;
    
    
    return 0;
    
}


uint8_t DHT11_Read_Bit(void)
{
    uint8_t time = 0;
    uint8_t level = 0;
    //等待低电平结束
    while(HAL_GPIO_ReadPin(GPIOB,GPIO_PIN_9) == GPIO_PIN_RESET && time < 100)
    {
        time++;
        delay_us(1);
    }
    
    delay_us(35);
    
    if(HAL_GPIO_ReadPin(GPIOB,GPIO_PIN_9) == GPIO_PIN_SET)
    {
        level = 1;
    }
    else 
    {
        level = 0;
    }

    time = 0;
    while(HAL_GPIO_ReadPin(GPIOB,GPIO_PIN_9) == GPIO_PIN_SET && time < 100)
    {
        time++;
        delay_us(1);
    }
    
    return level;
    
}


//1011 1111
//1->10->101->1011   10
uint8_t DHT11_Read_Byte(void)
{
	uint8_t i,dat = 0;
    for(i = 0; i < 8; i++)
	{
		dat <<= 1;
		dat |= DHT11_Read_Bit();
	}
	
	return dat;
}



//void DHT11_Read(void)
//{
//	  uint8_t humi_h,humi_l,temp_h,temp_l,crc,make_crc;
//		float humidity = 0, temperature = 0;
//    DHT11_Start();
//    if(DHT11_Check_Ack() == 0)
//    {
//        humi_h = DHT11_Read_Byte();
//        humi_l = DHT11_Read_Byte();
//        temp_h = DHT11_Read_Byte();
//        temp_l = DHT11_Read_Byte();
//        crc = DHT11_Read_Byte();
//    }
//    
//    make_crc = humi_h + humi_l + temp_h + temp_l;
//    
//    if(make_crc == crc)
//    {
//        humidity = humi_h + humi_l/10.0f;//整数和小数拼凑
//        temperature = temp_h + temp_l/10.0f;
//		
//				printf("温度：%.1f,湿度：%.1f\r\n",temperature,humidity);
//    }
//		
//		else
//		{
//				printf("ERROR\r\n");
//		}
//}


uint8_t DHT11_Read(float *p_humidity, float *p_temperature)
{
    // 入参合法性检查（防止空指针访问）
    if (p_humidity == NULL || p_temperature == NULL)
    {
        return 3; // 3-入参非法
    }
    
    uint8_t humi_h, humi_l, temp_h, temp_l, crc, make_crc;
    
    // 1. 发送DHT11启动信号
    DHT11_Start();
    
    // 2. 检查DHT11应答
    if (DHT11_Check_Ack() != 0)
    {
        printf("DHT11设备应答失败\r\n");
        return 1; // 应答失败，直接返回
    }
    
    // 3. 依次读取5个字节数据（湿度高8位、湿度低8位、温度高8位、温度低8位、校验和）
    humi_h = DHT11_Read_Byte();
    humi_l = DHT11_Read_Byte();
    temp_h = DHT11_Read_Byte();
    temp_l = DHT11_Read_Byte();
    crc    = DHT11_Read_Byte();
    
    // 4. 计算校验和并验证
    make_crc = humi_h + humi_l + temp_h + temp_l;
    if (make_crc == crc)
    {
        // 5. 指针解引用，将结果赋值到外部变量（地址传递的核心）
        *p_humidity = humi_h + (humi_l / 10.0f);  // 解引用操作，修改外部变量的值
        *p_temperature = temp_h + (temp_l / 10.0f);
        
//        // 可选：内部打印（也可以移除，由调用者决定是否打印）
//        printf("湿度：%.1f %%RH, 温度：%.1f ℃\r\n", *p_humidity, *p_temperature);
        
        return 0; // 执行成功
    }
    else
    {
        printf("温湿度数据校验位错误\r\n");
        return 2; // 校验失败
    }
}


