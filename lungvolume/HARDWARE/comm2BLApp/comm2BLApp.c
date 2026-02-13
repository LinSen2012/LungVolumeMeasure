#include "comm2BLApp.h"


//high byte value first send, low byte last (0x1234 = 0x12_0x34)
void Usart2_U16Data(u16 data)
{
		USART2_Send_Byte(data/100);                             
		USART2_Send_Byte(data%100);
}

//结束字节(0x5A,0xA5)
void Usart2_EndFlag(void)
{
			USART2_Send_Byte(0x5A);                                    
      USART2_Send_Byte(0xA5);	
}

 //启始字节(0xA5,0x5A)
void Usart2_StartFlag(void)
{
		  USART2_Send_Byte(0xA5);                            
      USART2_Send_Byte(0x5A);
}

void Usart2_SpecialFunction(u8 midu8)
{
		switch(midu8)
	{
			case 0x01:
			case 0x02:	
			case 0x03:
								USART2_Send_Byte(0xA3);
					      USART2_Send_Byte(0x3A);
				        USART2_Send_Byte(midu8);
								USART2_Send_Byte(0x3A);
					      USART2_Send_Byte(0xA3);	
				break;
			default:			
				break;				
	}
	return;
}


//void U

