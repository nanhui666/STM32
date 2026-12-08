#ifndef __24C02_H
#define __24C02_H

#include <stdint.h>

void My24C02_Init(void);
void My24C02_WriteByte(uint8_t MemAddress, uint8_t Data);
uint8_t My24C02_ReadByte(uint8_t MemAddress);

#endif
