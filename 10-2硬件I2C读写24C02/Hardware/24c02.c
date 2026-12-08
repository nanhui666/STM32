#include "stm32f10x.h"
#include "Delay.h"

/* 硬件 I2C 事件等待：带超时，避免总线异常时死等卡住整个程序 */
void My24C02_WaitEvent(I2C_TypeDef* I2Cx, uint32_t I2C_EVENT)
{
	uint32_t Timeout = 10000;
	while (I2C_CheckEvent(I2Cx, I2C_EVENT) != SUCCESS)
	{
		Timeout--;
		if (Timeout == 0)
		{
			break;
		}
	}
}

/* 24C02 是 I2C 接口的 EEPROM，它没有“寄存器”！
 * 它是一片 256 字节的存储器，寻址靠“存储地址”（0x00~0xFF）。
 *
 * 器件地址（7 位）：1010 A2 A1 A0，板子上 A2/A1/A0 全部接地：
 *   写：0xA0    读：0xA1
 *
 * 精英版接线（见 IO 引脚分配表）：24C02 的 SCL = PB6、SDA = PB7，
 * 正好是 STM32F103 的 I2C1 默认引脚（不需要重映射）。
 * 注意：I2C2 在 PB10/PB11，那是江协那边 MPU6050 模块的接线，本板用不到！
 */
#define My24C02_ADDRESS   0xA0

void My24C02_Init(void)
{
	/* 1. 开时钟：I2C1 挂在 APB1 上，GPIOB 挂在 APB2 上（两个不一样，容易漏） */
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_I2C1, ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
	
	/* 2. PB6(SCL)、PB7(SDA) 配置为复用开漏输出 */
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_OD;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6 | GPIO_Pin_7;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOB, &GPIO_InitStructure);
	
	/* 3. I2C1 参数配置 */
	I2C_InitTypeDef I2C_InitStructure;
	I2C_InitStructure.I2C_Mode = I2C_Mode_I2C;
	I2C_InitStructure.I2C_ClockSpeed = 50000;			// 50kHz，稳一点；24C02 最高支持 400kHz
	I2C_InitStructure.I2C_DutyCycle = I2C_DutyCycle_2;
	I2C_InitStructure.I2C_Ack = I2C_Ack_Enable;
	I2C_InitStructure.I2C_AcknowledgedAddress = I2C_AcknowledgedAddress_7bit;
	I2C_InitStructure.I2C_OwnAddress1 = 0x00;			// 只做主机时本机地址随便填
	I2C_Init(I2C1, &I2C_InitStructure);
	
	/* 4. 使能 I2C1 */
	I2C_Cmd(I2C1, ENABLE);
}

/* 在指定存储地址写入一个字节
 * 注意：EEPROM 写完一个字节后芯片内部要擦写约 5ms，
 * 这段时间它不应答，必须等够时间才能进行下一次读写。
 */
void My24C02_WriteByte(uint8_t MemAddress, uint8_t Data)
{
	/* --- 起始条件 + 器件地址（写） --- */
	I2C_GenerateSTART(I2C1, ENABLE);
	My24C02_WaitEvent(I2C1, I2C_EVENT_MASTER_MODE_SELECT);					// EV5：起始已发出
	
	I2C_Send7bitAddress(I2C1, My24C02_ADDRESS, I2C_Direction_Transmitter);
	My24C02_WaitEvent(I2C1, I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED);	// EV6：从机应答了
	
	/* --- 存储地址（相当于 MPU6050 的“寄存器地址”，但这里只是第几个存储单元） --- */
	I2C_SendData(I2C1, MemAddress);
	My24C02_WaitEvent(I2C1, I2C_EVENT_MASTER_BYTE_TRANSMITTED);				// EV8_2：这个字节真正发完
	
	/* --- 数据 --- */
	I2C_SendData(I2C1, Data);
	My24C02_WaitEvent(I2C1, I2C_EVENT_MASTER_BYTE_TRANSMITTED);				// EV8_2
	
	/* --- 停止条件 + 等 EEPROM 内部擦写 --- */
	I2C_GenerateSTOP(I2C1, ENABLE);
	Delay_ms(5);															// ★ 少了这句，紧接着读一定失败
}

/* 在指定存储地址读出一个字节
 * 流程：起始 -> 器件地址(写) -> 存储地址 -> 重复起始 -> 器件地址(读) -> 收数据 -> NACK + 停止
 */
uint8_t My24C02_ReadByte(uint8_t MemAddress)
{
	uint8_t Data;
	
	/* --- 先“假写”：告诉芯片要读哪个存储地址 --- */
	I2C_GenerateSTART(I2C1, ENABLE);
	My24C02_WaitEvent(I2C1, I2C_EVENT_MASTER_MODE_SELECT);					// EV5
	
	I2C_Send7bitAddress(I2C1, My24C02_ADDRESS, I2C_Direction_Transmitter);
	My24C02_WaitEvent(I2C1, I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED);	// EV6
	
	I2C_SendData(I2C1, MemAddress);
	My24C02_WaitEvent(I2C1, I2C_EVENT_MASTER_BYTE_TRANSMITTED);				// 等这一字节发完再发重复起始，否则会抢跑
	
	/* --- 重复起始 + 器件地址（读） --- */
	I2C_GenerateSTART(I2C1, ENABLE);
	My24C02_WaitEvent(I2C1, I2C_EVENT_MASTER_MODE_SELECT);					// EV5
	
	I2C_Send7bitAddress(I2C1, My24C02_ADDRESS, I2C_Direction_Receiver);
	My24C02_WaitEvent(I2C1, I2C_EVENT_MASTER_RECEIVER_MODE_SELECTED);		// EV6：进入接收模式
	
	/* --- 只读 1 个字节：先关应答（回 NACK）、再发停止，最后取数据 --- */
	I2C_AcknowledgeConfig(I2C1, DISABLE);
	I2C_GenerateSTOP(I2C1, ENABLE);
	
	My24C02_WaitEvent(I2C1, I2C_EVENT_MASTER_BYTE_RECEIVED);				// EV7：数据已到
	Data = I2C_ReceiveData(I2C1);
	
	I2C_AcknowledgeConfig(I2C1, ENABLE);									// 恢复应答，留给下次使用
	
	return Data;
}
