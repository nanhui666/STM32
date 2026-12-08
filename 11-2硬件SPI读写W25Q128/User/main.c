#include "stm32f10x.h"                  // Device header
#include "Delay.h"
#include "OLED.h"
#include "W25Q128.h"

uint8_t MID;
uint16_t DID;

uint8_t ArrayWrite[] = {0x55, 0x66, 0x77, 0x88};	// 要写入的数据
uint8_t ArrayRead[4];								// 读回来的数据



	

int main(void)
{
	
	Delay_ms(200);
	OLED_Init();
	W25Q128_Init();				
	OLED_ShowString(1, 1, "MID:");
	OLED_ShowString(1, 8, "DID:");
	OLED_ShowString(2, 1, "W:");
	OLED_ShowString(3, 1, "R:");
	W25Q128_ReadID(&MID, &DID);
	OLED_ShowHexNum(1, 5, MID, 2);
	OLED_ShowHexNum(1, 12, DID, 4);
	/* 写数据三步走：先擦除，再写，再读回验证 */
	W25Q128_SectorErase(0x000000);						// 擦除 0x000000 所在扇区（4KB）
	W25Q128_PageProgram(0x0000FF, ArrayWrite, 4);		// 从 0x000000 开始写 4 字节
	W25Q128_ReadData(0x000000, ArrayRead, 4);			// 读回 4 字节
	
	OLED_ShowHexNum(2, 3, ArrayWrite[0], 2);
	OLED_ShowHexNum(2, 6, ArrayWrite[1], 2);
	OLED_ShowHexNum(2, 9, ArrayWrite[2], 2);
	OLED_ShowHexNum(2, 12, ArrayWrite[3], 2);
	
	OLED_ShowHexNum(3, 3, ArrayRead[0], 2);
	OLED_ShowHexNum(3, 6, ArrayRead[1], 2);
	OLED_ShowHexNum(3, 9, ArrayRead[2], 2);
	OLED_ShowHexNum(3, 12, ArrayRead[3], 2);


	
	while (1)
	{
				// 周期性重刷：哪怕某一次通信抖了，0.5 秒内也会被正确内容覆盖
	}
}
