#include "stm32f10x.h"

void MySPI_W_SS(uint8_t BitValue)
{
	GPIO_WriteBit(GPIOB,GPIO_Pin_12,(BitAction)BitValue);
}
void MySPI_W_SCK(uint8_t BitValue)
{
	GPIO_WriteBit(GPIOB,GPIO_Pin_13,(BitAction)BitValue);
}
void MySPI_W_MOSI(uint8_t BitValue)
{
	GPIO_WriteBit(GPIOB,GPIO_Pin_15,(BitAction)BitValue);
}
uint8_t MySPI_R_MISO(void)
{
	return GPIO_ReadInputDataBit(GPIOB,GPIO_Pin_14);
}

void MySPI_Init(void)
{
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
	/* 注意：软件 SPI 用 GPIO 手动翻转电平，不需要开 SPI2 外设时钟 */

	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;			// CS：普通推挽输出（软件片选）
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_12;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOB, &GPIO_InitStructure);

	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;			// SCK=PB13、MOSI=PB15：普通推挽输出
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_13 | GPIO_Pin_15;
	GPIO_Init(GPIOB, &GPIO_InitStructure);

	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;				// MISO=PB14：上拉输入
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_14;
	GPIO_Init(GPIOB, &GPIO_InitStructure);
	
	MySPI_W_SS(1);			// 片选拉高
	MySPI_W_SCK(0);			// 模式 0，空闲时 SCK 为低
}
void MySPI_Strat(void)
{
	MySPI_W_SS(0);	
}
void MySPI_Stop(void)
{
	MySPI_W_SS(1);
}
uint8_t MySPI_SwapByte(uint8_t ByteSend)
{
	uint8_t i,ByteReceive=0x00;
	
	for(i=0;i<8;i++)
	{
	
	
		MySPI_W_MOSI(ByteSend & (0x80>>i)); 
		MySPI_W_SCK(1);
		if(MySPI_R_MISO()==1)
			{
					ByteReceive|=(0x80>>i);
			}
		MySPI_W_SCK(0);
	}
	return ByteReceive;
}
