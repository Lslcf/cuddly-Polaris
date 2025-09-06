#ifndef __GET_TEMP_H
#define __GET_TEMP_H
#include "config.h"
#include <stdio.h>
#include <stdlib.h>

SINGLE_SENSOR_Typedef * read_temp_humi(uint8_t sensor_id,uint16_t addr);
uint16_t swap_16(uint16_t data);
uint32_t swap_32(uint32_t val);
#endif
