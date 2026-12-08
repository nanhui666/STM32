#include "stm32f10x.h"                  // Device header
#include "Delay.h"
#include "LED.h"
#include "Key.h"
#include "OLED.h"
#include "serial.h"

int main(void)
{
	OLED_Init();
	Serial_Init();
	Serial_SendByte(0x41);
	
	uint8_t MyArray[]={0x42,0x43,0x44,0x45};
	Serial_SendArray(MyArray,4);
	
	Serial_SendString("HelloWorld!\r\n");
	Serial_SendNumber(12345,5);
	
	printf("Num=%d\r\n",111);
	char String[100];
	sprintf(String,"Num=%d\r\n",222);
	Serial_SendString(String);
	
	Serial_Printf("Num=%d\r\n",333);
	while(1)
	{
		
		
	}
}

