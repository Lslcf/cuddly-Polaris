#ifndef __CONFIG__H
#define __CONFIG__H
#include "stm32f1xx_hal.h"
#include "stm32f1xx.h"
#include <stdio.h>
#include <stdbool.h>
#include "cmsis_os.h"
#include "FreeRTOS.h" 
#include "task.h"
#include "crc.h"


#define DevId "SCJL230710001"
#pragma pack(1)
/****************************定义各数据包头和尾**************************/
typedef enum{
	TABLE_HEAD = 0XA0,
	TABLE_TAIL = 0XA1,
	TO_APP_HEAD = 0xA2,
	TO_APP_TAIL = 0xA3,
	_485_CMD_HEAD = 0xA4,
	_485_CMD_TAIL = 0xA5,
	WIFI_SSID_HEAD = 0xA6,
	WIFI_SSID_TAIL = 0xA7,
	TIME_TAMP_HEAD = 0xA8,
	TIME_TAMP_TAIL = 0xA9,
	//修改设备的ID
	CHANGE_ID_HEAD = 0XAA,
	CHANGE_ID_TAIL = 0XAB,

	//获取mqtt文件
	GET_FILE_HEAD  = 0XAC,
	GET_FILE_TAIL  = 0XAD,

	//设备的工作状态
	GET_DEV_STATUS_HEAD = 0XB1,
	GET_DEV_STATUS_TAIL = 0XB2,

	//传感器数值
	SENSOR_DATA_HEAD = 0xC1,
	SENSOR_DATA_TAIL = 0xC2
}HEAD_TAIL_CMD;

/***********************************三  485-控制器指令数据格式: ************************************/
typedef enum{
	GET_WIFI_SCAN = 0,//发送wifi扫描指令
	WIFI_CON_STA,//连接wifi
	WIFI_CON_STOP,//断开wifi
	WIFI_CON_OK,//告诉pc端wifi连接成功
	WIFI_CON_FAIL,//连接失败
	_4G_CON_STA,//连接4G
	_4G_CON_OK,//连接4G OK
	_4G_CON_FAIL,//连接4G 失败
	AIR_HEAT_LEARN_STA,//开始空调制热学习
	AIR_HEAT_LEARN_END,//结束空调制热学习
	AIR_CLOD_LEARN_STA,//开始空调制冷学习
	AIR_CLOD_LEARN_END,//结束空调制冷学习
	AIR_CLOSE_LEARN_STA,//开始空调关闭学习
	AIR_CLOSE_LEARN_END,//结束空调关闭学习
	DEV_ALIVE_PACK,//PC端发送心跳包
	DEV_ALIVE_PACK_BACK,//设备端回应心跳包
	GET_DEV_TABLE,//pc端获取设备表
}__485_CMD_;
	


/*1.pc端与设备端的简易指令格式:*/
typedef struct{
	HEAD_TAIL_CMD head;
	char id[20];
	__485_CMD_ cmd;
	HEAD_TAIL_CMD tail;
	uint16_t crc;
}__485_CMD_Type;


/* 2.传感器数据结构体*/
/******************传感器参数设定********************/
typedef enum{
		CO_ADDR 	= 	0x0200,
		CO2_ADDR 	= 	0x0210,
		SO2_ADDR 	= 	0x0220,
		Nh3_ADDR		=		0x0230
}SENSOR_ADDR;

typedef enum{
	READ_DATA = 0X03,
	WRITE_ADDR = 0X06
}SHT30_CMD;


typedef struct{
	uint8_t id;
	uint8_t cmd;
	uint8_t data_len;
	uint16_t data;
	uint16_t crc;
}SENSOR_READ_TypeDef;


typedef struct{
	uint8_t id;
	uint8_t cmd;
	uint16_t addr;
	uint16_t data_len;
	uint16_t crc;
}SENSOR_WRITE_TypeDef;

	/*3.单个传感器数据*/
typedef enum{
	SENSOR_OK = 0,
	SENSOR_DIS_CON = 1,
	SENSOR_FAIL = 2,
}SENSOR_STATUS;

typedef struct{
	uint16_t data;
	SENSOR_STATUS sensor_status;
}SINGLE_SENSOR_Typedef;
			
		
typedef struct {
		uint8_t head;
    char id[20];
    uint16_t co;
    uint16_t co2;
    uint16_t nh3;
    uint16_t cio2;
    SINGLE_SENSOR_Typedef single_co[4];
    SINGLE_SENSOR_Typedef single_co2[4];
    SINGLE_SENSOR_Typedef single_nh3[4];
    SINGLE_SENSOR_Typedef	single_cio2[4];
    uint8_t tail;
    uint16_t crc;
}TO_SENSOR_TYPE;		


/*********************串口接收整合包********************/
#define USARTx_RCV_MAX_LEN 300
typedef struct{
uint8_t ptr;
uint8_t arry[USARTx_RCV_MAX_LEN];
uint8_t count;
bool rcv_ok;
}USARTx_RCV_Typedef;

typedef struct{
bool mcu_to_pc_trig;
bool mcu_send_to_app_to_pc;
}TABBLE_TRIG;

#pragma pack()


extern TABBLE_TRIG table_update_trig;
extern USARTx_RCV_Typedef usart1_rcv;
extern USARTx_RCV_Typedef usart2_rcv;
extern USARTx_RCV_Typedef usart3_rcv;
extern UART_HandleTypeDef huart1;
extern UART_HandleTypeDef huart2;
extern UART_HandleTypeDef huart3;
extern TO_SENSOR_TYPE to_sensor;
#endif
