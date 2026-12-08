#include "stm32f10x.h"                  // Device header
#include "Delay.h"
#include "Buzzer.h"
#include "lightsensor.h"
#include "led.h"
int main(void)
{	LED_Init();
	Buzzer_Init();
	LightSensor_Init();
	Buzzer_ON();
	
	while(1)
	{
		
		if(LightSensor_Get()==1)
		{
			LED1_OFF();
			LED2_OFF();
			
			
			
		}
		else
		{LED1_ON();
			LED2_ON();
			Buzzer_ON();
		}

	}
}

