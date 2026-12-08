#include "stm32f10x.h"
#include "Delay.h"
#include "MySPI.h"
#include "W25Q128.h"
#include "W25Q128_Ins.h"



void W25Q128_Init(void)
{
	MySPI_Init();
	
	/* 上电“唤醒”：INIT 里发一次 0xAB 释放深度掉电状态。
	 * 注意：外挂 Flash 不受 MCU 复位影响，按复位键不会把它复位，
	 * 一旦它停在掉电/QPI 状态，只有重新上电或发 0xAB 才能恢复。
	 */
	MySPI_Strat();
	MySPI_SwapByte(W25Q64_RELEASE_POWER_DOWN_HPM_DEVICE_ID);
	MySPI_Stop();
	Delay_ms(1);					// tRES1，释放后要等一下才能发下一条命令
}

void W25Q128_ReadID(uint8_t *MID, uint16_t *DID)
{
	MySPI_Strat();
	MySPI_SwapByte(W25Q64_JEDEC_ID);
	*MID = MySPI_SwapByte(W25Q64_DUMMY_BYTE);		// 厂商 0x52（NM25Q 系列）
	*DID = MySPI_SwapByte(W25Q64_DUMMY_BYTE);		// 0x21
	*DID <<= 8;
	*DID |= MySPI_SwapByte(W25Q64_DUMMY_BYTE);		// 0x18 → 合计 0x2118，容量 16MB
	MySPI_Stop();
}

void W25Q128_WriteEnable(void)
{
	MySPI_Strat();
	MySPI_SwapByte(W25Q64_WRITE_ENABLE);
	MySPI_Stop();
}

void W25Q128_WaitBusy(void)
{
	uint32_t Timeout = 100000;
	
	MySPI_Strat();
	MySPI_SwapByte(W25Q64_READ_STATUS_REGISTER_1);
	while ((MySPI_SwapByte(W25Q64_DUMMY_BYTE) & 0x01) == 0x01)		// BUSY 位为 1 表示还在擦/写
	{
		Timeout --;
		if (Timeout == 0)
		{
			break;
		}
	}
	MySPI_Stop();
}
/* 页写入，一页 256 字节，一次不要超过一页，也不要在页中间跨页 */
void W25Q128_PageProgram(uint32_t Address, uint8_t *DataArray, uint16_t Count)
{
	uint16_t i;
	
	W25Q128_WriteEnable();
	
	MySPI_Strat();
	MySPI_SwapByte(W25Q64_PAGE_PROGRAM);
	MySPI_SwapByte(Address >> 16);
	MySPI_SwapByte(Address >> 8);
	MySPI_SwapByte(Address);
	for (i = 0; i < Count; i ++)
	{     
		MySPI_SwapByte(DataArray[i]);
	}
	MySPI_Stop();
	
	W25Q128_WaitBusy();
}

/* 扇区擦除，一个扇区 4KB。擦完之后该区域全变 0xFF */
void W25Q128_SectorErase(uint32_t Address)
{
	W25Q128_WriteEnable();
	
	MySPI_Strat();
	MySPI_SwapByte(W25Q64_SECTOR_ERASE_4KB);
	MySPI_SwapByte(Address >> 16);			// 24 位地址，高字节先发
	MySPI_SwapByte(Address >> 8);
	MySPI_SwapByte(Address);
	MySPI_Stop();
	
	W25Q128_WaitBusy();

}


/* 读取任意长度数据（地址自动递增，不跨页限制） */
void W25Q128_ReadData(uint32_t Address, uint8_t *DataArray, uint32_t Count)
{
	uint32_t i;
	
	MySPI_Strat();
	MySPI_SwapByte(W25Q64_READ_DATA);
	MySPI_SwapByte(Address >> 16);
	MySPI_SwapByte(Address >> 8);
	MySPI_SwapByte(Address);
	for (i = 0; i < Count; i ++)
	{
		DataArray[i] = MySPI_SwapByte(W25Q64_DUMMY_BYTE);
	}
	MySPI_Stop();
}
