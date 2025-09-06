#include "wifi.h"
#include "string.h"
WIFI_CFG_Typedef wifi_cfg = {
	.enable = false,
	.wif_conect_status = false,
};


ErrorStatus wifi_connect(void)
{
	memset(wifi_cfg.mqtt_con,0,sizeof(wifi_cfg.mqtt_con));
	if(wifi_cfg.enable == true){
		WIFI_STOP();
		vTaskDelay(500);
		WIFI_START();
		vTaskDelay(1000);
		memset(wifi_cfg.wifi_con,0,sizeof(wifi_cfg.wifi_con));
		memset(wifi_cfg.mqtt_con,0,sizeof(wifi_cfg.mqtt_con));
		
		memset(wifi_cfg.mqtt_sub,0,sizeof(wifi_cfg.mqtt_sub));
		memset(wifi_cfg.mqtt_pub,0,sizeof(wifi_cfg.mqtt_pub));
		
		strcat(wifi_cfg.wifi_con,"AT+AP=");
		strcat(wifi_cfg.wifi_con,wifi_cfg.name);
		strcat(wifi_cfg.wifi_con,",");
		strcat(wifi_cfg.wifi_con,wifi_cfg.pasw);
		strcat(wifi_cfg.wifi_con,"\r\n");
		
		strcat(wifi_cfg.mqtt_con,"AT+MQTTCLOUD=1.14.26.239,1883,admin,czy123456\r\n");
		
		if(sendCommand(wifi_cfg.wifi_con, "AP CONNECTED", 10,2) == SUCCESS){
			wifi_cfg.wif_conect_status = true;
		}else{
			wifi_cfg.wif_conect_status = false;
			table_update_trig.get_wifi_new_con = true;
			return ERROR;
		}
		
		if(sendCommand(wifi_cfg.mqtt_con, "ok", 5,2) == SUCCESS){
			wifi_cfg.wif_conect_status = true;
			wifi_cfg.enable = false;
			table_update_trig.get_wifi_new_con = false;
			return SUCCESS;
		}
		
		
	}
	vTaskDelay(1000);
	strcat(wifi_cfg.mqtt_con,"AT+MQTTCLOUD=1.14.26.239,1883,admin,czy123456\r\n");
	//HAL_UART_Transmit_IT(&huart2,wifi_cfg.mqtt_con,strlen((char*)wifi_cfg.mqtt_con)+1);
	if(sendCommand(wifi_cfg.mqtt_con, "ok", 5,2) == SUCCESS){
		wifi_cfg.wif_conect_status = true;
		wifi_cfg.enable = false;
		
		if(sendCommand("AT+GAPSTATUS\r\n", "AT+INFO=failed", 1,1) == SUCCESS){
			 wifi_cfg.wif_conect_status = false;
		   wifi_cfg.enable = true;
		 }else{
			return SUCCESS;
		 }
		 
	}
	
	return ERROR;
}

void wifi_init(void)
{
	GPIO_InitTypeDef GPIO_Init;

	GPIO_Init.Pin = WIFI_RST_PIN | WIFI_EN_PIN | IO0_EN_PIN | IO2_EN_PIN;
	GPIO_Init.Mode = GPIO_MODE_OUTPUT_PP;
	HAL_GPIO_Init(WIFI_RST_PORT, &GPIO_Init);
	WIFI_START();
	
}

ErrorStatus sendCommand(char *Command, char *Response, unsigned long Timeout,uint8_t send_count)
{
	char Time_Cont = 0;
	bool flag = false;
	for(;send_count-->0;){
	  usart3_rcv.rcv_ok = false;
		Time_Cont = 0;
		printf(Command); 		//∑¢ÀÕwifi÷∏¡Ó
		while (Time_Cont < Timeout )
		{
			Time_Cont++;
			vTaskDelay(1000);
			if(usart3_rcv.rcv_ok == true){
				usart3_rcv.rcv_ok = false;
				flag = true;
				if (strstr((char*)(usart3_rcv.arry), Response) != NULL)	
					
					return SUCCESS;
			}
		}
	}
	
	static uint8_t wifi_failed_count = 0;
	
	if( strcmp(Command,"AT+GAPSTATUS\r\n") == 0 ){
	
		if(flag == false){
				wifi_failed_count++; 
				if( wifi_failed_count > 20 ){
						wifi_failed_count = 0;
						wifi_cfg.wif_conect_status = false;
						wifi_cfg.enable = true;
				}	
		}else{
			wifi_failed_count = 0;
		}
	}
	


	return ERROR;
}
