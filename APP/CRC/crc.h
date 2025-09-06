#ifndef __CRC_H
#define __CRC_H
#include "config.h"
#include <stdio.h>
unsigned int CRC16_2_modbus(unsigned char *buf, int len);

uint16_t swap_16(uint16_t data);
uint32_t swap_32(uint32_t val);
#endif
