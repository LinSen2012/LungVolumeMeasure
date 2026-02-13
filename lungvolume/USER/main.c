///////////////W25Q16-(2097151)/////////////////
#include "stm32f10x.h"
//#include "stm32f10x_flash.h"
//#include "stdio.h"
#include "delay.h"
#include "sys.h"
#include "usart.h"
#include "key.h"            
#include "time.h"              

#include "spi2.h"
#include "w25q128.h"
#include "fvc.h"
#include "wkup.h"
#include "Adc.h"
#include "Sample.h"

/////////////引脚功能///////////////////
// K1~K5=PB12~PB15,PA8
// AT24C32_SCL=PB0
// AT24C32_SDA=PB1
// 电池采样=PA1
// LED4=PA5
// LED5=PA4

// MLT-05_switch=PB7
// LM393_1=PB6
// LM393_7=PB5
// 74HC74_5=PB4
// 屏  =串口3
// 蓝压=串口2
// 二氧化碳传感器
// Serial_number_p,

//////////全局变量/////////////
//    病历编号变量     地址
//Serial_number_p,  2097151
//2L校正值: 2097141,2097142     //2097141是整数，2097142是小数 
//3L校正值: 2097143,2097144     //2097143是整数，2097144是小数
//    流速: 2097145,2097146  
u16 Automatic_shutdown;                                //3分钟无操作计时，自动关机。
u8  Serial_number_p;                                   //测试者编号指针
                                                                      
u8 Whoo_hoo;                                           //呼吸源变量 

extern u8 Charging;                                    //充电显示 充电标志位 1=充电,0=未充电
extern u8 Screen_data[20];                             //屏接收数据数组 
                                  
extern u8 pagex; 

extern u16 giu;
extern u8 ceshi_on;
extern uint16_t g_ui16CalibCoeff;
extern uint8_t Q4Array[8][2];


//u8 CheckBleTimes = 0; ////count of CheckBleTimes ,if BLE has error,sound is blink ,or else sound is off
//void read_adc_value(uint8_t ch);
//u16 adc1,adc2;
//////////主程序///////////
int main(void)
{ 
	u16 i; 
  u8 W25QXX_Temp[6];         //临时数组
  //uint16_t Velocityflow=0;                                 //流速
  SystemInit(); 	 
	delay_init();	             //设置SysTick时钟
	NVIC_Configuration();      //设置NVIC中断分组	
	EXIC_Init(); 	
	Automatic_shutdown=0;
	
  LED3=0;
	YJ33=1; 										//打开3.3VA
  W25QXX_Init();	
  delay_ms(300);  
	uart2_init(19200);         //串口2初始化,蓝压通信(19200)
  uart3_init(115200);          //串口3初始化,彩屏通信   
	//TIM2_Init(1999,35999);   //TIM2初始化,1s延时        
	//TIM2_Init(20000 - 1,72 - 1);       //TIM2初始化,20ms延时  36000000 / 50
		
	InitCapture();      
	TIM4_Init(199,7199);       //TIM4初始化,100ms延时 	
	TIM1_Init(1999,35999);	   //TIM1初始化,1s延时 
	WKUP_Init();             //低功耗初始化	
	Adc_Init();
  Adc_DMA_Init();
	
	MLT_05=0;                  //打开蓝牙
	SOUNDS=0;                  //蜂鸣器关闭 
	PS3120A=1;                 //屏工作 
		
	key_Init();
	
  Q4_CON=1;	                //关闭涡轮风扇控制端  
	Q4ConWacth(0,1);
	
	//Q4_CON=0;	                 //打开涡轮风扇			
	//Q4ConWacth(0,0);	
	
	W25QXX_Read(&Serial_number_p,2097151,1);         //读病历编号指针,保存地址=2097151 	  
	if((Serial_number_p>100)||(Serial_number_p==0))   //病历编号等于大于100    
	{
		Serial_number_p=1;		
    W25QXX_Write(&Serial_number_p,2097151,1);      //初始化编号 	     	
	}
	W25QXX_Read(W25QXX_Temp,2097141,6);   
	i=W25QXX_Temp[2]*10;               
  //Velocityflow=W25QXX_Temp[4]*256+W25QXX_Temp[5];  	
	if((i>500)&&(i<=1000))                           //判断k_2000ml值是零或65535,则赋默认值680         	
		g_ui16CalibCoeff=i;		   
	else                                       
	{	
    W25QXX_Temp[0]=72;
		W25QXX_Temp[1]=0;                              //2L,3L的校准默认值是720  
    W25QXX_Temp[2]=72;
		W25QXX_Temp[3]=0;
		W25QXX_Write(W25QXX_Temp,2097141,4); 
    g_ui16CalibCoeff=720;	
  	Serial_number_p=1;                             //新机写默认个人参数         			
		W25QXX_Write(&Serial_number_p,2097151,1);      //初始化编号
  }	
		
	//因之前出现内存不足无法烧录程序的原因，为优化程序，计划将一些常量提前存储到W25QXX里，存储部分未来计划单独写一个程序，不在本程序里烧录
	u8 W25QXX_Temp_1[180] = { 4,2,90,95,42,6,10,0,0,
														10,2,71,91,84,62,21,0,0,
														24,2,83,94,47,78,70,0,0,
														30,2,98,90,97,81,47,1,0,
														4,2,43,18,01,91,34,0,0,
														83,1,13,50,76,65,13,0,0,
														81,1,96,85,13,15,16,0,0,
														27,2,21,86,25,64,81,7,0,
														44,2,32,74,61,12,79,44,0,
														46,2,62,3,0,27,14,54,0,
														93,1,88,98,94,74,2,0,0,
														88,1,83,45,67,67,2,0,0,
														91,1,77,62,61,40,4,0,0,
														77,1,74,32,27,35,2,0,0,
														76,1,15,4,82,44,3,0,0,
														77,1,90,87,67,21,5,0,0,
														64,1,99,61,71,33,4,0,0,
														42,1,10,90,86,88,0,0,0,
														52,1,7,39,64,22,2,0,0,
														93,1,20,69,73,77,30,0,0};
	W25QXX_Write(W25QXX_Temp_1,2097800,180);

	//Serial_number_p=99;  
  giu=0;	
  SOUNDS=1;	                                   
	delay_ms(300);
	LED3=1; 
	SOUNDS=0;	

	Tjc_Serial_number(Serial_number_p);                //显示病历号 	
	while(!pagex)                                  
  {
    Decoing_usart3();                            
	}
	USART3_Send_Text("click b0,1");                                  		
	Tjc_End(); 	
	Charging=0;
	
	Battery_pic_inital();
	Battery_pic();  	
	USART3_Send_Text("dim=40");                    //屏的亮度 1-100              		
	Tjc_End(); 
	TIM_ITConfig(TIM3,TIM_IT_CC1,DISABLE); 
	EXTI->IMR&=~(EXTI_Line6);                       //关闭外部中断 
	TIM_ClearITPendingBit(TIM1,TIM_FLAG_Update);     
	TIM_ITConfig(TIM1,TIM_IT_Update,ENABLE);        
	while(1)
	{	
		if(0==Charging)                       //充电时键盘不能用
		  KEY_Scan();

		USART2_Decode();		                  //蓝牙命令解码						
    if(Whoo_hoo==0)                       //                    
		{
			if(MeasureFinished())                       
		  {
				fvc_Changeover();
				OffMeasure();         	      
		  } 					 
    }

#if 0		
		////check BLE connection is OK and sound on delay off , or else sound is off 
		if(0 == MLT_05 && 5 > CheckBleTimes)
		{
		  if(0 == MLT_connection )
			{
			  SOUNDS=1;                  //蜂鸣器ON
				delay_ms(2000);
				SOUNDS=0;                  //蜂鸣器OFF				
			}
			else
			{
				SOUNDS=0;                  //蜂鸣器OFF
			}
			
			delay_ms(2000);
			CheckBleTimes++;
		}
#endif		
		
	}	
}


