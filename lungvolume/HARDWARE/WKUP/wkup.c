#include "wkup.h"
#include "delay.h"
#include "Key.h"
//#include "ds3231.h"
#include "usart.h"



//初始化
void WKUP_Init(void)
{   
    GPIO_InitTypeDef  GPIO_InitStructure;         
    NVIC_InitTypeDef NVIC_InitStructure;
    EXTI_InitTypeDef EXTI_InitStructure;
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA|RCC_APB2Periph_AFIO, ENABLE);   //
    GPIO_InitStructure.GPIO_Pin =GPIO_Pin_0;        //PA.0
    GPIO_InitStructure.GPIO_Mode =GPIO_Mode_IPD;    //下拉
    GPIO_Init(GPIOA, &GPIO_InitStructure);          //
    //使用外部中断
    GPIO_EXTILineConfig(GPIO_PortSourceGPIOA,GPIO_PinSource0); 
    EXTI_InitStructure.EXTI_Line = EXTI_Line0;      
    EXTI_InitStructure.EXTI_Mode = EXTI_Mode_Interrupt;     
    EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Rising;  
    EXTI_InitStructure.EXTI_LineCmd = ENABLE;
    EXTI_Init(&EXTI_InitStructure);                          
    NVIC_InitStructure.NVIC_IRQChannel = EXTI0_IRQn; 
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2; 
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 2;       
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;           
    NVIC_Init(&NVIC_InitStructure);              
    if(Check_WKUP()==0) 
			Sys_Standby();                                
}

//PA0中断检测
void EXTI0_IRQHandler(void)
{                                                       
    EXTI_ClearITPendingBit(EXTI_Line0);       
    if(Check_WKUP())                        //超过3s
    {         
      Sys_Enter_Standby();        			
    } 
} 

//连续按3S以上返回1
//其它返回0.
u8 Check_WKUP(void) 
{
  u8 t=0; 
  while(1)
  {
    if(WKUP_KD)
    {
      t++;            
      delay_ms(30);
      if(t>=100)
			{
				SOUNDS=1;
				delay_ms(100);
        SOUNDS=0;				
        return 1;
      }				
    }
		else                                 							
			return 0;    			
  }
} 



void Sys_Standby(void)
{  
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_PWR, ENABLE);	//使能PWR外设时钟
  PWR_WakeUpPinCmd(ENABLE);                           //使能唤醒管脚功能
	PWR_EnterSTANDBYMode();	                            //进入待命（STANDBY）模式 		 
}
//系统进入待机模式
void Sys_Enter_Standby(void)
{	

  SOUNDS=0;
	delay_ms(100);
  SOUNDS=0;					
	RCC_APB2PeriphResetCmd(0X01FC,DISABLE);	            //复位所有IO口
	Sys_Standby();
}

//中断,检测到PA0脚的一个上升沿.	  
//中断线0线上的中断检测
//void wkup_key(void)   
//{ 	
//	if(WKUP_KD!=RESET)                                  //检测PA0引脚是不是高电平，是=WKUP唤醒	 
//  { 
//    delay_ms(20);
//    while(WKUP_KD!=RESET)					    
//			delay_ms(500);                                		
//	  Sys_Enter_Standby();		
//  } 		
//}
