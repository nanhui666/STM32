#include "stm32f10x.h"                  // Device header
#include "Delay.h"
#include "Key.h"
#include "OLED.h"
#include "myi2c.h"
#include "24c02.h"

uint8_t KeyNum;
uint8_t Data;

int main(void)
{
	OLED_Init();
	Key_Init();
	My24C02_Init();				// 里面会调用 MyI2C_Init()，不用再单独调用

	OLED_ShowString(1,1,"24C02");
	OLED_ShowString(2,1,"W:");		// Write：写入的值
	OLED_ShowString(3,1,"R:");		// Read ：读回的值

	/* 上电不写，先读出 0x00 单元里上次保存的值，断电再上电它还在，
	 * 这就是 EEPROM 掉电不丢失的意义
	 */
	Data = My24C02_ReadByte(0x00);
	OLED_ShowHexNum(3,3,Data,2);

	while(1)
	{
		KeyNum = Key_GetNum();
		if(KeyNum == 1)
		{
			Data++;							// 每按一次 KEY1，值加 1
			My24C02_WriteByte(0x00,Data);	// 写入地址 0x00（函数内部已延时 5ms）
			OLED_ShowHexNum(2,3,Data,2);	// 显示写入值
			OLED_ShowHexNum(3,3,My24C02_ReadByte(0x00),2);	// 马上读回来验证
		}
	}
}
