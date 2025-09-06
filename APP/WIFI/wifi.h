#ifndef __WIFI_H
#define __WIFI_H 
#include "config.h" 
#include <stdbool.h>
#include <stdio.h>

#define WIFI_START() {HAL_GPIO_WritePin(WIFI_EN_PORT,WIFI_EN_PIN,GPIO_PIN_SET);\
											HAL_GPIO_WritePin(IO0_EN_PORT,IO0_EN_PIN,GPIO_PIN_SET);\
											HAL_GPIO_WritePin(IO2_EN_PORT,IO2_EN_PIN,GPIO_PIN_SET);}

#define WIFI_STOP() {HAL_GPIO_WritePin(WIFI_EN_PORT,WIFI_EN_PIN,GPIO_PIN_SET);\
											HAL_GPIO_WritePin(IO0_EN_PORT,IO0_EN_PIN,GPIO_PIN_SET);\
											HAL_GPIO_WritePin(IO2_EN_PORT,IO2_EN_PIN,GPIO_PIN_SET);}



ErrorStatus wifi_connect(void);
ErrorStatus sendCommand(char *Command, char *Response, unsigned long Timeout,uint8_t send_count);
#endif
