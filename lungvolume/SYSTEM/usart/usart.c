
#include "sys.h"
#include "usart.h"
#include "time.h"

#include "w25q128.h"
#include "delay.h"
#include "fvc.h"
#include "key.h"
#include <stdio.h>
#include "Adc.h"
#include "Sample.h"
////////////////////////////////////////////////////////////////////////////////// 	 
//如果使用ucos,则包括下面的头文件即可.
#if SYSTEM_SUPPORT_UCOS
#include "includes.h"					//ucos 使用	  
#endif
//////////////////////////////////////////////////////////////////////////////////	 
//本程序只供学习使用，未经作者许可，不得用于其它任何用途
//ALIENTEK STM32开发板
//串口1初始化		   
//正点原子@ALIENTEK
//技术论坛:www.openedv.com
//修改日期:2012/8/18
//版本：V1.5
//版权所有，盗版必究。
//Copyright(C) 广州市星翼电子科技有限公司 2009-2019
//All rights reserved
//********************************************************************************
//V1.3修改说明 
//支持适应不同频率下的串口波特率设置.
//加入了对printf的支持
//增加了串口接收命令功能.
//修正了printf第一个字符丢失的bug
//V1.4修改说明
//1,修改串口初始化IO的bug
//2,修改了USART_RX_STA,使得串口最大接收字节数为2的14次方
//3,增加了USART_REC_LEN,用于定义串口最大允许接收的字节数(不大于2的14次方)
//4,修改了EN_USART1_RX的使能方式
//V1.5修改说明
//1,增加了对UCOSII的支持
////////////////////////////////////////////////////////////////////////////////// 	  
 

//////////////////////////////////////////////////////////////////
//加入以下代码,支持printf函数,而不需要选择use MicroLIB	  
#if 1
#pragma import(__use_no_semihosting)             
//标准库需要的支持函数                 
struct __FILE 
{ 
	int handle; 
}; 

FILE __stdout;       
//定义_sys_exit()以避免使用半主机模式    
_sys_exit(int x) 
{ 
	x = x; 
} 
//重定义fputc函数 
int fputc(int ch, FILE *f)
{      
	while((USART1->SR&0X40)==0)   //循环发送,直到发送完毕   
  USART1->DR = (u8) ch;      
	return ch;
}
#endif 
 
#if EN_USART1_RX   //如果使能了接收
//串口1中断服务程序
//注意,读取USARTx->SR能避免莫名其妙的错误   	
//u8 USART1_RX_BUF[USART1_REC_LEN];               //接收缓冲,最大USART1_REC_LEN个字节.
u8 USART2_RX_BUF[15];       //接收缓冲
u8 USART2_RX_STA=0;         //接收状态标记
u8 USART2_RX_CON=0;         //接收个数
u8 USART2_RX_END=0;         //接收结束标记	  
///////////////////////////////////////
u8 USART3_RX_STA;           //串口3接收状态标记	  
u8 Screen_data[20];         //屏接收数据数组 

u8 key=0;          				  //触模屏按键返回值,0x表示:0页,x按键ID号
u8 ceshi_on=0;              //测试开始标志位,1表示测试,0表示停止测试结束
u8 ceshi_end=1;
u8 Command=0;               //接收上位机的命令。1：

u8 rx_buf[10];
extern u8 Serial_number_p; 
//extern u8 Serial_number_bak;
extern u16 Automatic_shutdown;
extern u8 Calibration;
extern u8 Whoo_hoo;

extern u16 giu;
extern uint8_t Q4Array[8][2];
extern u8 pagex;
extern u8 win_1;
extern u8 win_1_1;

extern bool s_bMeasureFinished, s_bUserStartMeasure;

extern u8 Done;
extern int Against1;



extern u8 monitor_page;

//初始化IO 串口1 
//bound:波特率
void uart1_init(u32 bound)
{
  //GPIO端口设置
  GPIO_InitTypeDef GPIO_InitStructure;
	USART_InitTypeDef USART_InitStructure;
	NVIC_InitTypeDef NVIC_InitStructure;
	 
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1|RCC_APB2Periph_GPIOA, ENABLE);	//使能USART1，GPIOA时钟
 	USART_DeInit(USART1);  //复位串口1
	//USART1_TX   PA.9
  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9; //PA.9
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;	//复用推挽输出
  GPIO_Init(GPIOA, &GPIO_InitStructure);          //初始化PA9
   
  //USART1_RX	  PA.10
  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10;
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;   // FLOATING;   //GPIO_Mode_IN_FLOATING;//浮空输入
  GPIO_Init(GPIOA, &GPIO_InitStructure);  //初始化PA10 
  //USART 初始化设置
	USART_InitStructure.USART_BaudRate = bound;//一般设置为9600;
	USART_InitStructure.USART_WordLength = USART_WordLength_8b;//字长为8位数据格式
	USART_InitStructure.USART_StopBits = USART_StopBits_1;//一个停止位
	USART_InitStructure.USART_Parity = USART_Parity_No;//无奇偶校验位
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;//无硬件数据流控制
	USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;	               //使能接收和发送模式  
  USART_Init(USART1, &USART_InitStructure); //初始化串口
  USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);//开启接收中断
  USART_Cmd(USART1, ENABLE);                    //使能串口 
	
	NVIC_InitStructure.NVIC_IRQChannel=USART1_IRQn;  
  NVIC_InitStructure.NVIC_IRQChannelCmd=ENABLE;  
  NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority=1;  
	NVIC_InitStructure.NVIC_IRQChannelSubPriority=1;  
  NVIC_Init(&NVIC_InitStructure);  
}

void uart2_init(u32 bound)
{
  //GPIO端口设置
  GPIO_InitTypeDef GPIO_InitStructure;
	USART_InitTypeDef USART_InitStructure;
	NVIC_InitTypeDef NVIC_InitStructure;
	 
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2,ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);	//使能USART2，GPIOA时钟
 	USART_DeInit(USART2);  //复位串口2
	//USART2_TX   PA.2
  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_2;         //PA.2
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;	  //复用推挽输出
  GPIO_Init(GPIOA, &GPIO_InitStructure);            //初始化PA2
   
  //USART3_RX	  PA.3
  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_3;
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;   // FLOATING;   //GPIO_Mode_IN_FLOATING;//浮空输入
  GPIO_Init(GPIOA, &GPIO_InitStructure);          //初始化PA3 
  //USART 初始化设置
	USART_InitStructure.USART_BaudRate = bound;     //一般设置为9600;
	USART_InitStructure.USART_WordLength = USART_WordLength_8b;//字长为8位数据格式
	USART_InitStructure.USART_StopBits = USART_StopBits_1;//一个停止位
	USART_InitStructure.USART_Parity = USART_Parity_No;//无奇偶校验位
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;//无硬件数据流控制
	USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;	               //使能接收和发送模式  
  USART_Init(USART2, &USART_InitStructure);        //初始化串口
  USART_ITConfig(USART2,USART_IT_RXNE,ENABLE);   //开启接收中断
  USART_Cmd(USART2, ENABLE);                       //使能串口 
	
	NVIC_InitStructure.NVIC_IRQChannel=USART2_IRQn;  
  NVIC_InitStructure.NVIC_IRQChannelCmd=ENABLE;  
  NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority=1;  
	NVIC_InitStructure.NVIC_IRQChannelSubPriority=1;  
  NVIC_Init(&NVIC_InitStructure);  
}

////////////////蓝压通信/////////////////////////////
void USART2_Send_Byte(u16 Data)                        
{   
  while(!(USART2->SR & USART_FLAG_TXE));
  USART2->DR = (Data & (uint16_t)0x01FF);      
}

void USART2_Send_IRdata2(u8 *data,u8 leng)
{ 
	u8 temp=0;	
	while(temp++<leng)
	{		  	
		USART2_Send_Byte(*data);  
		data++;	  
	}      	
}

/*********************************************/
//     USART2接收中断函数(蓝牙接收数据) 
/*********************************************/
void USART2_IRQHandler(void)
{		
  if(USART_GetITStatus(USART2, USART_IT_RXNE) != RESET)  //接收到数据
  {
		USART2_RX_BUF[USART2_RX_CON]=USART_ReceiveData(USART2);
		USART2_RX_CON++;
		if((USART2_RX_BUF[USART2_RX_CON-2]==0x5A)&&(USART2_RX_BUF[USART2_RX_CON-1]==0xA5))
		{
			USART2_RX_END=1;			
			
    }else if((USART2_RX_BUF[USART2_RX_CON-2]==0x6A)&&(USART2_RX_BUF[USART2_RX_CON-1]==0xA6))
		{
			USART2_RX_END=1;			
    }								
	  USART_ClearITPendingBit(USART2,USART_IT_RXNE);	       //清更新中断标志  
  }
}

///To solve age+height = 0x1A+0xA1= 0xBB ,etc, error;//20250822
u8 CheckAgeAndHeight(u8 buffage,u8 buffheight)
{
	if( buffage == 0 || buffheight ==0 || buffage ==0x0FF )
	{
		return 2; //
	}
	if( (buffage + buffheight == 0x0AA)
		  ||(buffage + buffheight == 0x0BB)
	    ||(buffage + buffheight == 0x0CC)
	    ||(buffage + buffheight == 0x0DD)
	    ||(buffage + buffheight == 0x0EE)
	    ||(buffage + buffheight == 0x0FF))
	{
      return 1;
	}

  
	return 0;
}	

void USART2_Decode(void)     
{
	u8 buf[10];
	u16 i;
  if(USART2_RX_END==1)
	{					
		USART2_RX_END=0;
		USART2_RX_CON=0;
		
	 	if((USART2_RX_BUF[7]==0x5A)&&(USART2_RX_BUF[8]==0xA5))
	 	{

			buf[0]=USART2_RX_BUF[0];           //A5
			buf[1]=USART2_RX_BUF[1];           //5A
			if(1 == USART2_RX_BUF[2]){
				
				buf[2] = 0XC4;
				
			} else{
				
				buf[2] = 0XC5;
				
			}

			if(CheckAgeAndHeight(USART2_RX_BUF[3],USART2_RX_BUF[4])==1)
			{
				USART2_RX_BUF[4] += 1; 
			}
			
			buf[3]=USART2_RX_BUF[3];           //年龄
			buf[4]=USART2_RX_BUF[4];           //身高
			buf[5]=USART2_RX_BUF[5];           //体重
					
			
			if(1 == USART2_RX_BUF[6]){
				
				buf[6] = 0XCA;
				
			} else{
				
				buf[6] = 0xB7;
				
			}

			buf[7]=USART2_RX_BUF[7];           //5A
			buf[8]=USART2_RX_BUF[8];		  	   //A5
//			rx_buf[0]=buf[0];           //A5
//			rx_buf[1]=buf[1];           //5A
//			rx_buf[2]=buf[2];           //性别
//			rx_buf[3]=buf[3];           //年龄
//			rx_buf[4]=buf[4];           //身高
//			rx_buf[5]=buf[5];           //体重
//			rx_buf[6]=buf[6];	         //吸烟
//			rx_buf[7]=buf[7];           //5A
//			rx_buf[8]=buf[8];		  	   //A5
			i=Serial_number_p*45-45;//Address;                         //保存在当前病历号内    			
			
			SOUNDS=1;	                                   
			delay_ms(100);	
			SOUNDS=0;	

			u8 Parameters[6]={buf[2],buf[3],buf[4],buf[5],buf[6],0x45}; //写默认个人参数  							        
			W25QXX_Write(Parameters,Serial_number_p*45-45,6);//Address

			W25QXX_Write(&Serial_number_p,2097151,1);
						
			win_1_1=1;
			
			u8 redadds[6];
 
//      Tjc_End();    	


			Tjc_ShowFamat_str_xx("n0.val=",Serial_number_p);	 //病历号
			
			i=Serial_number_p*45-45;  									
			W25QXX_Read(redadds,i,6);      			     
			if(redadds[0]==0xc4)
			{
			  USART3_Send_Text("个人信息.t3.txt=\"男\"");   
				Tjc_End();	
      }	
			else if(redadds[0]==0xc5)
			{
				USART3_Send_Text("个人信息.t3.txt=\"女\"");   
				Tjc_End();	
      }	
			USART3_Send_Text("个人信息.n1.val=");   
			USART3_Send_Byte(redadds[1]/100+0X30);
			USART3_Send_Byte((redadds[1]%100)/10+0X30);	
			USART3_Send_Byte(redadds[1]%10+0X30);               											
			Tjc_End();	
			USART3_Send_Text("个人信息.n2.val=");   
			USART3_Send_Byte(redadds[2]/100+0X30);
			USART3_Send_Byte((redadds[2]%100)/10+0X30);	
			USART3_Send_Byte(redadds[2]%10+0X30);               											
			Tjc_End();	
			USART3_Send_Text("个人信息.n3.val=");   
			USART3_Send_Byte(redadds[3]/100+0X30);
			USART3_Send_Byte((redadds[3]%100)/10+0X30);	
			USART3_Send_Byte(redadds[3]%10+0X30);               											
			Tjc_End();	
			if(redadds[4]==0xca)
			{
			   USART3_Send_Text("个人信息.t8.txt=\"是\"");          //吸烟
				 Tjc_End();
			}
			else if(redadds[4]==0xb7)
			{
				 USART3_Send_Text("个人信息.t8.txt=\"否\"");
				 Tjc_End();				
      }     			
			if(redadds[5]==0x45)
			{			  
				 USART3_Send_Text("t10.txt=\"ECSC\"");  			
				 Tjc_End();
			}
			else if(redadds[5]==2)
			{
				 USART3_Send_Text("t10.txt=\"AST\"");  			
				 Tjc_End();				
      }
			else if(redadds[5]==3)
			{
				 USART3_Send_Text("t10.txt=\"China\"");  			
				 Tjc_End();				
      }

    } 


		if((USART2_RX_BUF[7]==0x6A)&&(USART2_RX_BUF[8]==0xA6)) 
			{
				buf[0]=USART2_RX_BUF[0];           //A5
				buf[1]=USART2_RX_BUF[1];           //5A
				
				if(1 == USART2_RX_BUF[2]){

					USART3_Send_Text("page 主菜单");             //退出 
					Tjc_End();
					delay_ms(50);
					USART3_Send_Text("click b0,1");             
					Tjc_End();
				                          	
					Battery_pic();
					Whoo_hoo=3;		    		
					pagex=1;
					win_1=1;
					
					Tjc_Serial_number(Serial_number_p);             //病历号    	
					TIM_Cmd(TIM4,DISABLE);
					TIM_Cmd(TIM3,DISABLE);	 		
					TIM_Cmd(TIM2,DISABLE);	
					EXTI->IMR&=~(EXTI_Line6); 
					
//					USART2_Send_Byte(0xA3);
//					USART2_Send_Byte(0x3A);
//					USART2_Send_Byte(0x01);
//					USART2_Send_Byte(0x3A);
//					USART2_Send_Byte(0xA3);						
					Usart2_SpecialFunction(0x01);

					
				}else if(2 == USART2_RX_BUF[2]){
					
					USART3_Send_Text("page 测试中");               //肺功能
					Tjc_End();
					s_bMeasureFinished = false;
					s_bUserStartMeasure = false;
				
					Battery_pic();                                 //变换介面时,显示电池图标       			
					Tjc_Serial_number(Serial_number_p);
					//Switching1=0;                                  //RS2105?NC-COM??
					//Switching2=0; 	                               //RS2105?NC-COM??				       			
          SwitchOpt(0);

					EXTI->IMR|=EXTI_Line6;
					TIM_Cmd(TIM3,ENABLE);								
					Whoo_hoo=0;
					ceshi_on=1;
					Done=0;		
					delay_ms(100);
					giu=0;
					Against1 = 0;					
//					USART2_Send_Byte(0xA3);
//					USART2_Send_Byte(0x3A);
//					USART2_Send_Byte(0x02);
//					USART2_Send_Byte(0x3A);
//					USART2_Send_Byte(0xA3);	
					Usart2_SpecialFunction(0x02);
					
				}else if(3 == USART2_RX_BUF[2]){
					
					USART3_Send_Text("page 呼吸监测");
					Tjc_End();
					Tjc_Serial_number(Serial_number_p);

				
					Battery_pic();                                //变换介面时,显示电池图标       		
					//Switching1=1;                                  //RS2105?NC-COM??
					//Switching2=1; 	                               //RS2105?NC-COM?? 		
				  SwitchOpt(1);
					Whoo_hoo=1;                                    //呼吸标志位置1	                          
					monitor_page=0; 
					//ceshi_on=1;			
					
					pagex=19;

					TIM_Cmd(TIM2,ENABLE);		
					TIM_Cmd(TIM4,ENABLE); 		
					EXTI->IMR|=EXTI_Line6; 				
					
//					USART2_Send_Byte(0xA3);
//					USART2_Send_Byte(0x3A);
//					USART2_Send_Byte(0x03);
//					USART2_Send_Byte(0x3A);
//					USART2_Send_Byte(0xA3);
						Usart2_SpecialFunction(0x03);
					
				}

				buf[3]=USART2_RX_BUF[3];           //年龄
				buf[4]=USART2_RX_BUF[4];           //身高
				buf[5]=USART2_RX_BUF[5];           //体重
				buf[6]=USART2_RX_BUF[6];

				buf[7]=USART2_RX_BUF[7];           //5A
				buf[8]=USART2_RX_BUF[8];		  	   //A5
		
		}
		
    for(i=0;i<10;i++)
    {
			USART2_RX_BUF[i]=0;
			buf[i]=0;
    }			
		     
  }	
}


/////////////////////////////////////////////
//               屏按键值 
/////////////////////////////////////////////
void Decoing_usart3(void)                    //屏解码       
{ 	  
	u16 i;   
  if(USART3_RX_STA)
  { 
    USART3_RX_STA=0; 
                         
    switch (Screen_data[0])          
    {
			case 0x65:                             //键值返回值
			{
			   switch (Screen_data[1])     
         {				
				   case 1:                                      											 				  		 
					  switch (Screen_data[2])               //控件ID号
					  {
              case 1:                             //设置键按下  	               
  							break;   	
              case 2:                             //肺功能测试键按下									
							  break;
              case 3:                            //呼吸检测键按下	  
 							case 4:                            //呼吸检测退出	  		
							  break;
							case 5:                            //1页面号 	
							  Tjc_Serial_number(Serial_number_p); 
                pagex=1; 
							  break;			
							case 13:   //key=0x0D;LED5=0;                //历史记录键按下  	
                break;   	
            }
            break; 						
          case 2:                                          //设置处返回  	                       
             if(Screen_data[2]==3)
             {  
               Tjc_ShowFamat_str_xx("page0.n0.val=",Serial_number_p);											 
             }						 					 					   
						 break;
					case 4:                                            //0.5L校准
					   if(Screen_data[2]==2)						   
             {
							 //Calibration=1; 
               //ceshi_on=1; 
             }  							
             break;												 
          case 6:              
              if(Screen_data[2]==4)                          //历史记录 
              { 
				        Tjc_ShowFamat_str_xx("page0.n0.val=",Serial_number_p);								
              }								
						  break;          
           case 11:                                                   //从测试数据页面返回到测试页面						
					   if(Screen_data[2]==0x12)                                    
             {
							 Tjc_ShowFamat_str_xx("main.n0.val=",Serial_number_p);	 
               ceshi_on=1;	               							
             }													          
             break;
           case 16:                                                  //从测试数据页面退出到主页面			
             if(Screen_data[2]==0x1A)                                    
             {
							 Tjc_ShowFamat_str_xx("main.n0.val=",Serial_number_p);							 
               ceshi_on=1;	               							
             }													          
             break;            
	      }
        break;				
		  }
      case 0xff:                                 //测试完后,返回系统时间              			           				
				i=Screen_data[1]*45-45;                  //测试完后，编号加1           				       	
				W25QXX_Write(&Screen_data[2],i+39,6); 			
			break;	
			case 0xae:                                                //查看历史记录,				      
				i=Screen_data[1]*45-45;                                        	
			break;
      case 0xad:    //fd                                                //查看历史记录个人测试及时间信息 	 	 
      break;    	
      case 0xfc:                                       //删除该条记录,
           { 
             //j=Screen_data[1];
			       for(i=6;i<38;i++)  	      		
			       { 							 
					     //AT24C32_WR_Byte(((j*3)-41)+i,0);
               delay_ms(10);               				 
             }                                   						 
           }   
           break;		 					 
			case 0xfb:                                      //删除全部记录 
           {
						 break;
					 }
           						
    }	       
  }
}

//////////////////////////////////////

//初始化IO 串口3 
//bound:波特率
void uart3_init(u32 bound)
{
	GPIO_InitTypeDef GPIO_InitStructure;
	USART_InitTypeDef USART_InitStructure;
	NVIC_InitTypeDef NVIC_InitStructure;	 
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART3,ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB,ENABLE);	    //使能USART3，GPIOB时钟	
	USART_DeInit(USART3);  //复位串口3
  //USART3 ?????
	//USART3_TX,PB10
  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10; 
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;	      //??????
  GPIO_Init(GPIOB, &GPIO_InitStructure);                //???PB10  	
  //USART3_RX,PB11
  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_11;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
  GPIO_InitStructure.GPIO_Mode =GPIO_Mode_IPU;          //????
  GPIO_Init(GPIOB, &GPIO_InitStructure);                //???PB11
  
  USART_InitStructure.USART_BaudRate = bound;           //?????9600;
	USART_InitStructure.USART_WordLength = USART_WordLength_8b;//???8?????
	USART_InitStructure.USART_StopBits = USART_StopBits_1;//?????
	USART_InitStructure.USART_Parity = USART_Parity_No;   //??????
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;//????????
	USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;	//????
  USART_Init(USART3,&USART_InitStructure);        //?????
  USART_ITConfig(USART3,USART_IT_RXNE,ENABLE);    //??????
  USART_Cmd(USART3, ENABLE);                      //???? 	
	//Usart3 NVIC ??
  NVIC_InitStructure.NVIC_IRQChannel = USART3_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority=1 ;//?????
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;		  //????1
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;			    //IRQ????
	NVIC_Init(&NVIC_InitStructure);	                        //??????????VIC???	
}

/////////////////屏通信/////////////////////////////////////////////////////////
void USART3_Send_Byte(u16 Data)                   //和屏通信
{   
  while (!(USART3->SR & USART_FLAG_TXE));
  USART3->DR = (Data & (uint16_t)0x01FF);      
}

void Tjc_End(void)                                //屏通信结束码
{
	USART3_Send_Byte(0xff);
	USART3_Send_Byte(0xff);
	USART3_Send_Byte(0xff);  
}

void USART3_Send_Text(char *Data)                    
{
    while (!(USART3->SR & USART_FLAG_TXE));
	  while(*Data!='\0')
    { 
			while(USART_GetFlagStatus(USART3,USART_FLAG_TXE)==RESET){};			
		  USART3->DR = ((u8)(*Data) & (uint16_t)0x01FF);      
      Data++;
    }
}

////////////////////////////////////////
// i是不要三个ff之外的需接收数据 
// i=1 个人信息设置确定键(  )
// i=2 
//
//
////////////////////////////////////////
void USART3_IRQHandler(void)                	             //串口中断程序
{	
  static u8 i=0; 	
  if(USART_GetITStatus(USART3,USART_IT_RXNE) != RESET)     //判断是不是接收中断
	{ 
		Screen_data[i]=USART_ReceiveData(USART3);  //是(USART1->DR),读接收缓冲区数据		  
		i++;

			if((Screen_data[i-3]==0xff)&&(Screen_data[i-2]==0xff)&&(Screen_data[i-1]==0xff))   		//接收以0xff,0xff,0xff接尾的数据			
      { 
				if(Screen_data[0]==0xff)                            
				{
				  ceshi_end=1;            	                        //测试结束,返回系统时间  	   				
          USART3_RX_STA=1;i=0; 		
        }				
       	else
				{   
           USART3_RX_STA=1;
           i=0;
           
        } 		                                             						

			}    			                        	
  }
}
////////////////////////////////////////////////////////////////////////////////

#endif	

