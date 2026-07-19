#include "string.h"
#include <stdio.h>
#include <stdint.h>

#define CONNECT_HEADER			0x01
#define PUB_HEADER				0x03
#define SUBSCRIBE_HEADER		0x08

static int32_t MQTT_GetRemainBytes(uint32_t len, uint8_t* buf)
{
    uint32_t bytes = 0;
    // 假设len = 500
    for (bytes = 1; bytes <= 4; bytes++)
    {
        // 1. *buf = len % 128 = 116
        // 2. len = len / 128 = 500 / 128 = 3
        // 4. *buf = len % 128 = 3 % 128 = 3 = 0X03
        // 5. buf[0] = 0XF4, buf[1] = 0X03
        *buf = len % 128;
        len /= 128;
        
        // 剩余长度超过 1 字节, bit 置 1
        // 3.len > 3, *buf = *buf | 0X80 = 116 | 0X80 = 0XF4
        if (len > 0)
        {
            *buf |= 0X80;
            buf++;
        }
        else
        {
            return bytes;
        }
    }
    return -1;
}


//pkg_max_len：最大长度
unsigned short mqtt_make_pkg_connect(char *pkg, unsigned short pkg_max_len)
{
	//剩余长度
	char *remainingLen1 = NULL;
	char *remainingLen2 = NULL;
	char *start = pkg;
	
	char *clientId = "ESP01_TJXQ";   //设备名
	char *userName = "j9NnffB4Cw";   //产品ID
	char *passwd = "version=2018-10-31&res=products%2Fj9NnffB4Cw%2Fdevices%2FESP01_TJXQ&et=1846637825&method=md5&sign=Ortzmjn8srElUO6WFRmQBg%3D%3D";
	//TOKEN
	unsigned short keeplive = 60;
	//固定头
	unsigned char fixed_header_flag = 0x00;
	*(pkg++) = ((CONNECT_HEADER << 4) & 0xf0) | (fixed_header_flag & 0x0f);    
	
	//剩余长度
	//表示当前报文剩余部分的字节数，包括可变报头和负载的数据。
	//剩余长度不包括用于编码剩余长度字段本身的字节数。
	//在后面赋值
	remainingLen1 = pkg++;
	remainingLen2 = pkg++;
	
	//可变头
	*pkg++ = 0x00;
	*pkg++ = 0x04;
	*pkg++ = 'M';
	*pkg++ = 'Q';
	*pkg++ = 'T';
	*pkg++ = 'T';
	
	//协议版本  3.1.1   -> 0x04
	*pkg++ = 0x04;
	
	//连接标志： 用户名			密码        clean session
	*pkg++ = (0x01 << 7) | (0x01 << 6) | (0x01 << 1);
	
	//保活
	*pkg++ = (keeplive >> 8) & 0xff;   //第九字节   高8位
	*pkg++ = keeplive & 0xff;    //第十字节   低8位                 
	
	//客户端标识符 (ClientId) 长度
	int clientIdLen = strlen(clientId);
	*pkg++ = (clientIdLen >> 8) & 0xff;
	*pkg++ = clientIdLen & 0xff;
	
	//客户端标识符 (ClientId) 内容
	for(int i = 0; i < clientIdLen; i++)
	{
		*pkg++ = clientId[i];
	}
	
	//用户名 长度
	int userNameLen = strlen(userName);
	*pkg++ = (userNameLen >> 8) & 0xff;
	*pkg++ = userNameLen & 0xff;
	
	//用户名 内容
	for(int i = 0; i < userNameLen; i++)
	{
		*pkg++ = userName[i];
	}
	
	//密码 长度
	int passwdLen = strlen(passwd);
	*pkg++ = (passwdLen >> 8) & 0xff;
	*pkg++ = passwdLen & 0xff;
	
	//密码 内容
	for(int i = 0; i < passwdLen; i++)
	{
		*pkg++ = passwd[i];

	}
	
	unsigned short len = pkg - remainingLen2 - 1;

	do {
        *remainingLen1 = len & 0x7F;
        if(len > 127)
		{			
            *remainingLen1 |= 0x80;
		}
        len = len >> 7;
    } while(*remainingLen1++ & 0x80);
  
	return pkg - start;
}

unsigned short mqtt_make_pkg_sub(char *pkg, unsigned short pkg_max_len, char *sub)
{
	char *remainingLen1 = NULL;
	char *start = pkg;

	//固定头
	unsigned char fixed_header_flag = 0x02;
	*pkg++ = ((SUBSCRIBE_HEADER << 4) & 0xf0) | (fixed_header_flag & 0x0f);
	
	//剩余长度
	//表示当前报文剩余部分的字节数，包括可变报头和负载的数据。
	//剩余长度不包括用于编码剩余长度字段本身的字节数。
	//在后面赋值
	remainingLen1 = pkg++;
	
	//可变头
	*pkg++ = 0x00;
	*pkg++ = 0x0A;

	//有效载荷 长度
	unsigned short sublen = strlen(sub); //有效载荷质量位
	*pkg++ = (sublen >> 0x08) & 0xff;
	*pkg++ = sublen & 0xff;
	
	//有效载荷 主题
	for(int i = 0; i < sublen; i++)
	{
		*pkg++ = sub[i];
	}
	//有效载荷 质量
	*pkg++ = 0x01;
	
	unsigned short len = pkg - remainingLen1 - 1;
	
    *remainingLen1 = len;
        
	return pkg - start;
}
 




unsigned short mqtt_make_pkg_pub(char *pkg, unsigned short pkg_max_len, char *topic, char *dat, unsigned short datlen, unsigned char qos)
{
	//剩余长度
	//char *remainingLen1 = NULL;
	char *start = pkg;
	unsigned int thelen = 0;
	int ret = 0;
	//固定头
	unsigned char fixed_header_flag = (qos & 0x3) << 1;
	*pkg++ = ((PUB_HEADER << 4) & 0xf0) | (fixed_header_flag & 0x0f);
	
	//剩余长度
	//表示当前报文剩余部分的字节数，包括可变报头和负载的数据。
	//剩余长度不包括用于编码剩余长度字段本身的字节数。
	//在后面赋值
	
	//测试可变头长度
	int topic_len = strlen(topic);
	
	thelen = topic_len + 2 + datlen;
	
	printf("thelen is %d\r\n", thelen);
	
	
	ret = MQTT_GetRemainBytes(thelen, (uint8_t *)pkg);
	pkg += ret;

	//可变头 主题长度
	*pkg++ = (topic_len >> 8) & 0xff;
	*pkg++ = topic_len & 0xff;
	
	//可变头 主题名
	for(int i = 0; i < topic_len; i++)
	{
		*pkg++ = topic[i];
	}
	//可变头 报文标识符（固定）
//	*pkg++ = 0x00;
//	*pkg++ = 0x0a;
	
	//有效载荷 长度
//	*pkg++ = (datlen >> 0x08) & 0xff;
//	*pkg++ = datlen & 0xff;
	
	//有效载荷
	for(int i = 0; i < datlen; i++)
	{
		*pkg++ = dat[i];
	}
	
	//unsigned short len = pkg - remainingLen1 - 1;
	//printf("src the len is %d\r\n", len);
    //*remainingLen1 = len & 0x7F;
       
	return pkg - start;
}















