#include "stm32f10x.h"
#include "myi2c.h"
#include "Delay.h"

/* 24C02 是 I2C 接口的 EEPROM，它没有“寄存器”！
 * 它是一片 256 字节的存储器，寻址靠“存储地址”（0x00~0xFF），
 * 读写流程和 MPU6050 的“写寄存器地址 + 读寄存器”很像，但这里的
 * 地址是存储单元地址，不是芯片内部寄存器编号。
 *
 * 器件地址（7 位）：1010 A2 A1 A0，板子上 A2/A1/A0 全部接地，
 * 所以 7 位地址是 0x50，左移 1 位并补上读写位：
 *   写：0x50<<1 | 0 = 0xA0
 *   读：0x50<<1 | 1 = 0xA1
 */
#define My24C02_ADDRESS   0xA0

void My24C02_Init(void)
{
	MyI2C_Init();
}

/* 在指定存储地址写入一个字节
 * 注意：EEPROM 写完一个字节后，芯片内部要花约 5ms 擦写，
 * 这段时间它不会应答，必须等够时间才能进行下一次读写。
 */
void My24C02_WriteByte(uint8_t MemAddress, uint8_t Data)
{
	MyI2C_Start();
	MyI2C_SendByte(My24C02_ADDRESS);			// 器件地址 + 写
	MyI2C_ReceiveAck();
	MyI2C_SendByte(MemAddress);					// 存储地址（相当于 MPU6050 的寄存器地址）
	MyI2C_ReceiveAck();
	MyI2C_SendByte(Data);						// 要写入的数据
	MyI2C_ReceiveAck();
	MyI2C_Stop();
	
	Delay_ms(5);		// 等待 EEPROM 内部写入完成（少了这句，紧接着读会失败）
}

/* 在指定存储地址读出一个字节
 * 流程：写器件地址 -> 写存储地址 -> 重复起始 -> 写器件地址(读) -> 读数据 -> 发 NACK -> 停止
 */
uint8_t My24C02_ReadByte(uint8_t MemAddress)
{
	uint8_t Data;
	
	MyI2C_Start();
	MyI2C_SendByte(My24C02_ADDRESS);			// 器件地址 + 写
	MyI2C_ReceiveAck();
	MyI2C_SendByte(MemAddress);					// 先告诉芯片要读哪个存储地址
	MyI2C_ReceiveAck();
	
	MyI2C_Start();								// 重复起始条件（不停止总线，直接重新开始）
	MyI2C_SendByte(My24C02_ADDRESS | 0x01);		// 器件地址 + 读
	MyI2C_ReceiveAck();
	Data = MyI2C_ReceiveByte();
	MyI2C_SendAck(1);							// 只读 1 个字节，主机回 NACK
	MyI2C_Stop();
	
	return Data;
}
