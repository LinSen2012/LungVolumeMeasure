#ifndef __COMM2BLAPP_H
#define __COMM2BLAPP_H

#include "usart.h"

//high byte value first send, low byte last (0x1234 = 0x12_0x34)
void Usart2_U16Data(u16 data);

//结束字节(0x5A,0xA5)
void Usart2_EndFlag(void);

 //启始字节(0xA5,0x5A)
void Usart2_StartFlag(void);


void Usart2_SpecialFunction(u8 midu8);


#endif 

