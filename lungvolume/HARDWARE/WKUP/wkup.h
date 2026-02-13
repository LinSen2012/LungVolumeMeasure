#ifndef __WKUP_H
#define __WKUP_H

#include "sys.h"
//////////////////////////////////////////////////////////////////////////////////	 
//本程序只供学习使用，未经作者许可，不得用于其它任何用途
//ALIENTEK战舰STM32开发板
//待机唤醒 代码	   
//正点原子@ALIENTEK
//技术论坛:www.openedv.com
//修改日期:2012/9/7
//版本：V1.0
//版权所有，盗版必究。
//Copyright(C) 广州市星翼电子科技有限公司 2009-2019
//All rights reserved									  
//////////////////////////////////////////////////////////////////////////////////
					    
#define WKUP_KD PAin(0)			       //PA0 检测是否外部WK_UP按键按下  
void Sys_Enter_Standby(void);	     //系统进入待机模式
//void wkup_key(void);             //判断手动进入待机模式 
u8 Check_WKUP(void); 
void Sys_Standby(void);
void WKUP_Init(void);

#endif
