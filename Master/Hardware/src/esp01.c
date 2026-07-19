#include "esp01.h"
#include "loop_buffer.h"
#include "mqtt.h"

#define RECV_BUFFER_SIZE 200
#define MAX_MQTT_LEN 512
#define DATA_BUFFER_SIZE 512

uint8_t recv_data_len_handle_finish = 0;   // 数据长度处理完成标志
node_t recv_data_from_net;
uint8_t recv_recv_data_len = 0;
uint8_t recv_buffer[RECV_BUFFER_SIZE];
uint8_t recv_num = 0;
uint8_t recv_r_flag = 0;
uint8_t at_ack_sta[50] =  {0x00};

uint8_t recv_data_len_start_flag = 0;

loop_buffer_t uart_loop_buffer;


uint8_t recv_plus_flag = 0;
uint8_t recv_I_flag = 0;
uint8_t recv_P_flag = 0;
uint8_t recv_D_flag = 0;


char *pub_topic = "$sys/j9NnffB4Cw/ESP01_TJXQ/thing/property/post";
char *sub_topic = "$sys/j9NnffB4Cw/ESP01_TJXQ/thing/property/set";
char *reply_topic = "$sys/j9NnffB4Cw/ESP01_TJXQ/thing/property/set_reply";

char buffer[MAX_MQTT_LEN] = {0x00};
char data_buffer[DATA_BUFFER_SIZE] = {0x00};
char json_id[32] = {0x00};
char json_reply[128] = {0x00};

node_t handle_recv_data_from_net;


extern uint32_t keep_live_cont;
extern uint32_t temp_read_cont;
extern uint32_t pub_cont;



int esp8266_add_byte_to_rxbuff(uint8_t dat)
{
    if(recv_data_len_handle_finish == 1)
    {
        recv_data_from_net.data[recv_data_from_net.len++] = dat;
        if(recv_recv_data_len == recv_data_from_net.len)
        {
            loop_buffer_write(&uart_loop_buffer, &recv_data_from_net);
            memset(&recv_data_from_net, 0, sizeof(recv_data_from_net));
            recv_data_len_handle_finish = 0;
            memset(recv_buffer, 0, RECV_BUFFER_SIZE);
            recv_num = 0;
        }
    }
    if(recv_data_len_start_flag == 1)
    {
        if(dat != ':') recv_recv_data_len = recv_recv_data_len * 10 + (dat - '0');
        else { recv_data_len_start_flag = 0; recv_data_len_handle_finish = 1; }
    }
    if(recv_num < RECV_BUFFER_SIZE) recv_buffer[recv_num++] = dat;

    switch(dat)
    {
        case '\r': recv_r_flag = 1; break;
        case '\n':
            if(recv_r_flag == 1)
            {
                if(strstr((char *)recv_buffer, "SEND OK") != NULL) at_ack_sta[AT_ACK_SEND_OK] = 1;
                else if(strstr((char *)recv_buffer, "OK") != NULL) at_ack_sta[AT_ACK_OK] = 1;
                else if(strstr((char *)recv_buffer, "ERROR") != NULL) at_ack_sta[AT_ACK_ERROR] = 1;
                memset(recv_buffer, 0, RECV_BUFFER_SIZE);
                recv_num = 0;
            }
            recv_r_flag = 0;
            break;
        case '>': at_ack_sta[AT_ACK_SEND_READY] = 1; memset(recv_buffer, 0, RECV_BUFFER_SIZE); recv_num = 0; break;
        case '+': recv_plus_flag = 1; break;
        case 'I': if(recv_plus_flag) { recv_plus_flag = 0; recv_I_flag = 1; } break;
        case 'P': if(recv_I_flag) { recv_I_flag = 0; recv_P_flag = 1; } break;
        case 'D': if(recv_P_flag) { recv_P_flag = 0; recv_D_flag = 1; } break;
        case ',': if(recv_D_flag) { recv_D_flag = 0; recv_data_len_start_flag = 1; recv_recv_data_len = 0; } break;
    }
    return 0;
}


int ESP01_Send_Cmd(char *cmd,AT_ACK_ENUM acktype,uint16_t timeout)
{

  at_ack_sta[acktype] = 0;
  HAL_UART_Transmit(&huart2,(uint8_t *)cmd,strlen(cmd),1000);
  do
  {
    HAL_Delay(1);
    timeout--;
  }while((at_ack_sta[acktype]!= 1)&&(timeout > 0));

  return (timeout == 0) ? -1:0;

}

int ESP01_Send_Dat(uint8_t *dat, uint16_t len, uint16_t timeout_ms)
{
    char cmdBuff[32] = {0};
    sprintf(cmdBuff, "AT+CIPSEND=%d\r\n", len);
    if(ESP01_Send_Cmd(cmdBuff, AT_ACK_SEND_READY, 1000) == 0)
    {
        at_ack_sta[AT_ACK_SEND_OK] = 0;
        HAL_UART_Transmit(&huart2, dat, len, 1000);
        do
        {
          HAL_Delay(1);
          timeout_ms--;
        } while((at_ack_sta[AT_ACK_SEND_OK] != 1) && (timeout_ms > 0));

        return (timeout_ms == 0) ? -2 : 0;
    }
    return -1;
}

uint32_t temp_count = 0;
float humidity = 0, temperature = 0;


void ESP01_Init(void)
{
		int ret = 0;
		uint16_t len = 0;

    ret = ESP01_Send_Cmd("AT\r\n",AT_ACK_OK,1000);
    if(ret == -1)
    {
      printf("AT指令测试失败\r\n");
    }
    else if(ret == 0)
    {
      printf("AT指令测试成功\r\n");
    }

    ret = ESP01_Send_Cmd("AT+CWMODE=1\r\n",AT_ACK_OK,1000);
    if(ret == -1)
    {
      printf("设置WiFi模式失败\r\n");
    }
    else if(ret == 0)
    {
      printf("设置WiFi模式成功\r\n");
    }

    ret = ESP01_Send_Cmd("AT+CWQAP\r\n",AT_ACK_OK,1000);
    if(ret == -1)
    {
      printf("断开WiFi连接失败\r\n");
    }
    else if(ret == 0)
    {
      printf("断开WiFi连接成功\r\n");
    }
    ret = ESP01_Send_Cmd("AT+CWJAP=\"QQ\",\"3517490087\"\r\n",AT_ACK_OK,10000);
    if(ret == -1)
    {
      printf("连接WiFi失败\r\n");
    }
    else if(ret == 0)
    {
      printf("连接WiFi成功\r\n");
    }
    ret = ESP01_Send_Cmd("AT+CIPSTART=\"TCP\",\"mqtts.heclouds.com\",1883\r\n",AT_ACK_OK,10000);
    if(ret == -1)
    {
      printf("连接MQTT服务器失败\r\n");
    }
    else if(ret == 0)
    {
      printf("连接MQTT服务器成功\r\n");
    }

    printf("onenet connect\r\n");
    memset(buffer, 0, MAX_MQTT_LEN);
    len = mqtt_make_pkg_connect(buffer,MAX_MQTT_LEN);
    ESP01_Send_Dat((uint8_t *)buffer,len,3000);
}
void ESP01_Loop(void)
{

	static uint8_t subscribe_set_flag = 0;
	int ret = 0;
	uint16_t len = 0;
	static int msg_id = 1;
	float temp_val = 0.0f,humi_val = 0.0f;
	static uint8_t light_a = 0;

    if(subscribe_set_flag == 0)
    {
        memset(buffer, 0, MAX_MQTT_LEN);
        len = mqtt_make_pkg_sub(buffer, MAX_MQTT_LEN, sub_topic);
        if(ESP01_Send_Dat((uint8_t *)buffer,len,1000) == 0)
        {
          subscribe_set_flag = 1;
          printf("subscribe is success\r\n");
        }
    }

    ret = loop_buffer_read(&uart_loop_buffer,&handle_recv_data_from_net);
    if(ret == 0)
    {
      uint8_t msg_type = handle_recv_data_from_net.data[0] & 0xF0;
      if( msg_type == 0x30)
      {
        if(handle_recv_data_from_net.len > 4)
        {

          uint16_t json_len = handle_recv_data_from_net.len - 4;
          uint8_t *json_data = handle_recv_data_from_net.data + 4; // 跳过MQTT固定头部，获取JSON数据

          memset(json_id, 0, 32); // 清空ID缓存
          char *json_str = (char *)json_data;

          // 1. 查找JSON中的消息ID
          char *id_start = strstr(json_str, "\"id\":\"");
          if(id_start != NULL)
          {
              id_start += 6;
              char *id_end = strchr(id_start, '\"');
              if(id_end != NULL)
              {
                  uint16_t id_len = id_end - id_start;
                  if(id_len < 32)
                  {
                      strncpy(json_id, id_start, id_len);
                      json_id[id_len] = '\0';
                  }
              }
          }



          if(strstr(((char *)handle_recv_data_from_net.data + 4),"\"light_a\":true"))
          {
            light_a = 1;
            g_pending_cmd = CMD_LED_ON;
            printf("MQTT-> LED is ON\r\n");
          }
          else if(strstr(((char *)handle_recv_data_from_net.data + 4),"\"light_a\":false"))
          {
            light_a = 0;
            g_pending_cmd = CMD_LED_OFF;
            printf("MQTT-> LED is OFF\r\n");
          }

          	// 补光灯
						if(strstr(((char *)handle_recv_data_from_net.data + 4),"\"fill_light\":true"))
						{
								g_fill_light_state = 1;
							  printf("MQTT -> Fill Light ON\r\n");
								if (g_pending_cmd == CMD_NONE) g_pending_cmd = CMD_FILL_LIGHT_ON;
						}
						else if(strstr(((char *)handle_recv_data_from_net.data + 4),"\"fill_light\":false"))
						{
								g_fill_light_state = 0;
								 printf("MQTT -> Fill Light OFF\r\n");
								if (g_pending_cmd == CMD_NONE) g_pending_cmd = CMD_FILL_LIGHT_OFF;
						}

						// 水泵 0-100
						char *pump_str = strstr(((char *)handle_recv_data_from_net.data + 4),"\"pump\":");
						if (pump_str)
						{
								if (strstr(pump_str, "true")) {
										g_pending_value = 1;
										printf("MQTT -> Pump ON\r\n");
								} else {
										g_pending_value = 0;
										printf("MQTT -> Pump OFF\r\n");
								}
								if (g_pending_cmd == CMD_NONE) g_pending_cmd = CMD_PUMP;
						}

						// 舵机
						char *servo_str = strstr(((char *)handle_recv_data_from_net.data + 4),"\"servo\":");
						if (servo_str)
						{
							if (strstr(servo_str, "true")) {
								g_pending_value = 90;  /* true -> 90度 */
								printf("MQTT -> Servo ON (90deg)\r\n");
							} else {
								g_pending_value = 0;   /* false -> 0度 */
								printf("MQTT -> Servo OFF (0deg)\r\n");
							}
							if (g_pending_cmd == CMD_NONE) g_pending_cmd = CMD_SERVO;
						}
						char *am = strstr(((char *)handle_recv_data_from_net.data + 4), "\"auto_mode\"");
						if (am)
						{
								char *colon = strchr(am + 10, ':');
								if (colon)
								{
										char *val = colon + 1;
										while (*val == ' ' || *val == '\t') val++;
										if (strncmp(val, "true", 4) == 0 || strncmp(val, "\"true\"", 6) == 0
												|| *val == '1')
										{
												g_manual_override = 0;
												g_pending_cmd   = CMD_NONE;
												g_pending_value = 0;
												printf("MQTT -> Auto Mode ENABLED\r\n");
										}
										else if (strncmp(val, "false", 5) == 0 || strncmp(val, "\"false\"", 7) == 0
															 || *val == '0')
										{
												g_manual_override = 1;
												printf("MQTT -> Auto Mode DISABLED\r\n");
										}
								}
						}


          printf("Immediate status report sent (light_a: %s)\r\n", light_a ? "true" : "false");
        }


          memset(json_reply, 0, sizeof(json_reply));
          sprintf(json_reply,"{\"id\":\"%s\",\"code\":200,\"msg\":\"success\"}",json_id);



          memset(buffer, 0, MAX_MQTT_LEN);
          len = mqtt_make_pkg_pub(buffer, MAX_MQTT_LEN, reply_topic, json_reply, strlen(json_reply), 0);
          ESP01_Send_Dat((uint8_t *)buffer, len, 1000);
      }
    }

    if(pub_cont >= 5000)
		{
			pub_cont = 0;
			memset(data_buffer, 0, sizeof(data_buffer));
			int pos = sprintf(data_buffer,
			"{\"id\":\"%d\",\"version\":\"1.0\",\"params\":{",
			msg_id++);

			pos += sprintf(data_buffer + pos,
										"\"temp\":{\"value\":%.1f},"
										"\"humi\":{\"value\":%.1f},"
										"\"co2\":{\"value\":%d},"
										"\"light\":{\"value\":%d},"
										"\"soil\":{\"value\":%d},"
										"\"fill_light\":{\"value\":%s},"
										"\"servo\":{\"value\":%s},"
										"\"pump\":{\"value\":%s},"
										"\"light_a\":{\"value\":%s}}}",
										g_slave_data[0].temp,
										g_slave_data[0].humi,
										g_slave_data[0].co2,
										g_slave_data[0].light,
										g_slave_data[0].soil,
										g_fill_light_state ? "true" : "false",
										g_servo_angle? "true" : "false",
										g_pump_state ? "true" : "false",
										light_a ? "true" : "false");


			memset(buffer, 0, MAX_MQTT_LEN);
			len = mqtt_make_pkg_pub(buffer, MAX_MQTT_LEN, pub_topic, (char *)data_buffer, strlen((char *)data_buffer), 0);
			ESP01_Send_Dat((uint8_t *)buffer, len, 1000);
		}


    if(keep_live_cont >= 2000)
    {
      keep_live_cont = 0;
      buffer[0] = 0xC0;
      buffer[1] = 0x00;
      if(ESP01_Send_Dat((uint8_t *)buffer,2,1000) == 0)
      {
        printf("MQTT心跳包发送成功\r\n");
      }
    }



}