#ifndef __SPI2_H
#define __SPI2_H
#include "sys.h"

void SPI2_Init(void);              //初始化SPI口
void SPI_SetSpeed(u8 SpeedSet);    //设置SPI速度
u8 SPI_ReadWriteByte(u8 TXData);   //SPI总线读取一个字节

#endif
