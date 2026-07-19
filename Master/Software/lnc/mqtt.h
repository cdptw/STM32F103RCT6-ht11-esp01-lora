#ifndef __MQTT_H__
#define __MQTT_H__

unsigned short mqtt_make_pkg_connect(char *pkg, unsigned short pkg_max_len);
unsigned short mqtt_make_pkg_sub(char *pkg, unsigned short pkg_max_len, char *sub);
unsigned short mqtt_make_pkg_pub(char *pkg, unsigned short pkg_max_len, char *topic, char *dat, unsigned short datlen, unsigned char qos);

#endif /* __MQTT_H__ */
