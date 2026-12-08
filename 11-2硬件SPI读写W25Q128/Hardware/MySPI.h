#ifndef __MYSPI_H
#define __MYSPI_H

 void MySPI_Init(void);
 void MySPI_Strat(void);
 void MySPI_Stop(void);
 uint8_t MySPI_SwapByte(uint8_t ByteSend);

 /* 下面四个是软件 SPI 的“位级”操作，调试时可以直接调用 */
 void MySPI_W_SS(uint8_t BitValue);
 void MySPI_W_SCK(uint8_t BitValue);
 void MySPI_W_MOSI(uint8_t BitValue);
 uint8_t MySPI_R_MISO(void);

#endif

