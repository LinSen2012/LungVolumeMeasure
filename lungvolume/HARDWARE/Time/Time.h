#ifndef _TIME_H
#define _TIME_H
#include "stm32f10x.h"

void TIM1_Init(u16 arr,u16 psc);
void TIM2_Init(u16 arr,u16 psc);
void TIM4_Init(u16 arr,u16 psc);
void EXIC_Init(void);  
u16 Absorptivity(u8, float);
void Flow_rate(void); 			                              //ºôÎüÁ÷
void ChargingaaDisplay(void);                           //³äµçÏÔÊ¾     
#endif
