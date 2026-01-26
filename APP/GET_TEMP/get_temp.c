#include "get_temp.h"
#include "crc.h"
#include "string.h"



SINGLE_SENSOR_Typedef * read_temp_humi(uint8_t sensor_id,uint16_t addr)
{
		static SINGLE_SENSOR_Typedef data;
		static SENSOR_READ_TypeDef sensor_read;
	  static SENSOR_WRITE_TypeDef sensor_write;
		static uint16_t crc;
	
		usart2_rcv.rcv_ok = false;
		
		sensor_write.id = sensor_id;		//发送读取指令
		sensor_write.cmd = READ_DATA;
		sensor_write.addr = swap_16(addr);
		sensor_write.data_len = 0X0100;
		sensor_write.crc = CRC16_2_modbus((uint8_t*)&sensor_write,sizeof(SENSOR_WRITE_TypeDef)-2);
		
		HAL_UART_Transmit(&huart2,(uint8_t*)&sensor_write,sizeof(SENSOR_WRITE_TypeDef),0xffff);
		uint8_t time_count = 0;
	  while( !usart2_rcv.rcv_ok ){
				if( time_count++ > 10) break;
				vTaskDelay(50);
		}
		
	
		
		if(usart2_rcv.rcv_ok){	//接收
			
			usart2_rcv.rcv_ok = false;
			memcpy((uint8_t*)&sensor_read,usart2_rcv.arry,sizeof(SENSOR_READ_TypeDef));
			
			sensor_read.crc = swap_16(sensor_read.crc);
			sensor_read.data = swap_16(sensor_read.data);
			
			crc = CRC16_2_modbus((uint8_t *)usart2_rcv.arry,sizeof(SENSOR_READ_TypeDef)-2);
			
			if(crc == sensor_read.crc && sensor_read.id == sensor_id){
				data.data = sensor_read.data;
				return &data;
			}
			
			memset(usart2_rcv.arry,0,sizeof(SENSOR_READ_TypeDef));
		}
  return NULL;

}

