#include "time.h"
#include "delay.h"
#include "sys.h" 
#include "usart.h"

#include "Key.h" 
#include "wkup.h" 
#include "fvc.h" 
//#include "ds3231.h"
#include "Adc.h"
#include <stdbool.h>
#include "Sample.h"
#include <math.h>
#include "w25q128.h"

extern u16 giu;
extern u8 ceshi_on;
extern u8 pagex; 
extern u16 Automatic_shutdown;                            
extern u8 Whoo_hoo;
extern u8 monitor_page;
extern u8 readAge[2];

float pressure_coeff;
float pressure_coeff_1;
u8 W25QXX_Temp_2[9];
		
//extern uint8_t Calibration;                                                    //校准标志位,正常测量模式=0,校准测量模式=1

u8 wh_s;                                                            //呼吸标志位
u16 h_pef;                                                     //呼吸流速 
//u16 Velocity;                                                     //呼吸流速 
u8 Number_breaths;                                                  //呼吸率
u8 Charging;                                                   //充电=1，不充电=0 
////////////                         

float period_now = 10000.0;

uint8_t uHuXiDirection;  
int Against1;

uint16_t MEP = 0, relative_MEP,  score_MEP, last_MEP = 0,current_test_max_MEP = 0, max_MEP = 0;

uint16_t MIP = 0, relative_MIP, score_MIP, last_MIP = 0,  current_test_max_MIP = 0, max_MIP = 0;

u8 test_MEP_control = 0, test_MIP_control = 0;
u8 train_level = 1;

u16 send_uart_count = 0;

///////////
//volatile bool g_bTimerFlag = false; 
//extern float flowRate;
//////////////////////////////////
//      定时器1延时初始化程序 
//////////////////////////////////   
void TIM1_Init(u16 arr,u16 psc)
{
	TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;                          	
	NVIC_InitTypeDef NVIC_InitStructure;
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_TIM1,ENABLE);   	
	TIM_TimeBaseStructure.TIM_Period = arr;                           
	TIM_TimeBaseStructure.TIM_Prescaler=psc;                          
	TIM_TimeBaseStructure.TIM_ClockDivision=0x0;                       
	TIM_TimeBaseStructure.TIM_CounterMode=TIM_CounterMode_Up;   
  TIM_TimeBaseStructure.TIM_RepetitionCounter=0; 	
	TIM_TimeBaseInit(TIM1, & TIM_TimeBaseStructure);                   //定时器初始化
	TIM_ARRPreloadConfig(TIM1,ENABLE);	                               //自动重装载
	TIM_Cmd(TIM1,ENABLE);                                              //使能定时器1
	//TIM_ITConfig(TIM1,TIM_IT_Update,ENABLE);                         //使能中断	
  NVIC_InitStructure.NVIC_IRQChannel=TIM1_UP_IRQn;
  NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
  NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
  NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
  NVIC_Init(&NVIC_InitStructure);
}


///////////////////////////////////////////
//          定时器4延时初始化程序  
///////////////////////////////////////////
void TIM4_Init(u16 arr,u16 psc)
{ 
	TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
  NVIC_InitTypeDef NVIC_InitStructure;
  RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM4,ENABLE);
  TIM_DeInit(TIM4);   
  TIM_TimeBaseStructure.TIM_Period =arr;                           //重装载值  //TimeOut = ((Prescaler + 1) * (Period + 1) ) / TimeClockFren; TIM_SetCounter(TIM3,0)             
  TIM_TimeBaseStructure.TIM_Prescaler =psc;                        //预分频值  //TIM_SetCounter(TIM3,0);   
  TIM_TimeBaseStructure.TIM_ClockDivision =0x0;  
  TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;
  TIM_TimeBaseInit(TIM4, &TIM_TimeBaseStructure);
  TIM_ClearFlag(TIM4, TIM_FLAG_Update);
  TIM_ITConfig(TIM4, TIM_IT_Update, ENABLE);
  TIM_ARRPreloadConfig(TIM4, ENABLE);	                             //自动重装载
  
  TIM_ITConfig(TIM4,TIM_IT_Update,ENABLE);                         //使能中断
  NVIC_InitStructure.NVIC_IRQChannel = TIM4_IRQn;                  //
  NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
  NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
  NVIC_InitStructure.NVIC_IRQChannelCmd=ENABLE;
  NVIC_Init(&NVIC_InitStructure);	 
}

void TIM4_IRQHandler(void)        
{  
  static u8 i,j,z,q;  
	TIM_ClearITPendingBit(TIM4,TIM_IT_Update);          //清除中断标志位   
  if(Whoo_hoo==1)                                     //呼吸监测
	{
		
		if(0==monitor_page){
			
			j++,i++,z++;     				  					 			 
			if(0 == uHuXiDirection)                                        //正反向判断,1是正转,0反转 
			{ 					       																					
				if(wh_s==0)
				{									
					USART3_Send_Text("呼吸监测.t0.txt=\"呼\"");	         							
					Tjc_End();		
					i=Absorptivity(i, 10.0/2);                            //呼吸率
		
					q=0;				
					Automatic_shutdown=0; 
					if(i<151)                                      //呼吸率小于35显示       
					{
						USART3_Send_Text("呼吸监测.n0.val=");
						USART3_Send_Byte(i/100+0X30);
						USART3_Send_Byte((i%100)/10+0X30);	
						USART3_Send_Byte(i%10+0X30);               								
						Tjc_End();
						Number_breaths=i;                           //通信呼吸率         					
					}														
					i=0;
					j=0;		
					wh_s=1;											            					
				}
				if((z>=10)&&(q==0))                              //控制流速显示的速度 
				{	
					Flow_rate();				
					Send_data(Whoo_hoo,1); 									                     
					z=0;
				}						
			}				 
			else if(0 < uHuXiDirection)                                    
			{ 							  					
				if(wh_s==1)
				{	
					USART3_Send_Text("呼吸监测.t0.txt=\"吸\"");	            
					Tjc_End();           					            									
					giu=0;	
					wh_s=0;					 						
					j=0;		                      																								             	    							
				}
				if((z>=10)&&(q==0))                              //控制流速显示的速度 
				{	
					Flow_rate();				
					Send_data(Whoo_hoo,2); 									
					z=0;
				}								
			}					
			
		}


	} else if(Whoo_hoo==2){                                     //呼吸训练
			send_uart_count ++;	
					
			if(period_now > 0) {

				if(0 == uHuXiDirection) 
				{
					for(i=0;i<10;i++){

						if(train_level == (i + 1)) {
							W25QXX_Read(W25QXX_Temp_2,2097800 + i*9,9);
							pressure_coeff = W25QXX_Temp_2[0]*0.01 + W25QXX_Temp_2[1]*1.00;
							pressure_coeff_1 = W25QXX_Temp_2[2]*0.01 + W25QXX_Temp_2[3]*1.00 + W25QXX_Temp_2[4]*100.00 + W25QXX_Temp_2[5]*10000.00 + W25QXX_Temp_2[6]*1000000.00 + W25QXX_Temp_2[7]*100000000.00 + W25QXX_Temp_2[8]*10000000000.00;
							MEP = pressure_coeff_1*pow(period_now, -pressure_coeff);
							break;
						}						
					}

					if(readAge[0]==0xc4)
					{
						relative_MEP = (MEP*100.0/(120 - 0.41*readAge[1]))*(5.0/train_level);
					}	
					else if(readAge[0]==0xc5)
					{
						relative_MEP = (MEP*100.0/(108 - 0.61*readAge[1]))*(5.0/train_level);
					}	

					
					if(last_MEP < MEP) {
						last_MEP = MEP;					
						test_MEP_control ++;						
					}
					
					if(MEP < 3) {						
						last_MEP = MEP;						
						test_MEP_control = 0;						
					}

					if(2 == test_MEP_control) {								
						test_MEP_control = 0;						
						current_test_max_MEP = MEP;						
						score_MEP = relative_MEP;						
					}

					if(score_MEP <= relative_MEP) {						
						score_MEP = relative_MEP;
					}
					
					if(current_test_max_MEP <= MEP) {						
						current_test_max_MEP = MEP;
					}
					
					if(max_MEP < current_test_max_MEP) {						
						max_MEP = current_test_max_MEP;						
					}
          
					
					if(Automatic_shutdown < 10 && send_uart_count >= 5){						
						send_uart_count = 0;						
						if(MEP < 100) {
							USART3_Send_Text("呼吸训练.n28.val=");		 
							USART3_Send_Byte(0+0x30); 				
							USART3_Send_Byte(MEP/10+0X30); 			
							USART3_Send_Byte(MEP%10+0X30); 	
							Tjc_End(); 
						} else if((MEP>=100)&&(MEP<1000)) {
							USART3_Send_Text("呼吸训练.n28.val=");
							USART3_Send_Byte(MEP/100+0X30); 							
							USART3_Send_Byte((MEP%100)/10+0X30); 			
							USART3_Send_Byte(MEP%10+0X30); 	
							Tjc_End(); 
						}

						if(relative_MEP < 100) {
							USART3_Send_Text("j1.val=");		 
							USART3_Send_Byte(0+0x30); 				
							USART3_Send_Byte(relative_MEP/10+0X30); 			
							USART3_Send_Byte(relative_MEP%10+0X30); 	
							Tjc_End();							
							USART3_Send_Text("呼吸训练.n0.val=");		 
							USART3_Send_Byte(0+0x30); 				
							USART3_Send_Byte(score_MEP/10+0X30); 			
							USART3_Send_Byte(score_MEP%10+0X30); 	
							Tjc_End(); 							
						} else if((relative_MEP>=100)&&(relative_MEP<1000)) {
							USART3_Send_Text("j1.val=100");
							Tjc_End(); 							
							USART3_Send_Text("呼吸训练.n0.val=100");	
							Tjc_End(); 							
						}
						
						if(current_test_max_MEP < 100) {
							USART3_Send_Text("呼吸训练.n30.val=");		 
							USART3_Send_Byte(0+0x30); 				
							USART3_Send_Byte(current_test_max_MEP/10+0X30); 			
							USART3_Send_Byte(current_test_max_MEP%10+0X30); 	
							Tjc_End();  							
						} else if((current_test_max_MEP>=100)&&(current_test_max_MEP<1000)) {
							USART3_Send_Text("呼吸训练.n30.val=");
							USART3_Send_Byte(current_test_max_MEP/100+0X30); 							
							USART3_Send_Byte((current_test_max_MEP%100)/10+0X30); 			
							USART3_Send_Byte(current_test_max_MEP%10+0X30); 	
							Tjc_End(); 
						}

						if(max_MEP < 100) {

							USART3_Send_Text("呼吸训练.n32.val=");		 
							USART3_Send_Byte(0+0x30); 				
							USART3_Send_Byte(max_MEP/10+0X30); 			
							USART3_Send_Byte(max_MEP%10+0X30); 	
							Tjc_End();							
						} else if((max_MEP>=100)&&(max_MEP<1000)) {
							USART3_Send_Text("呼吸训练.n32.val=");
							USART3_Send_Byte(max_MEP/100+0X30); 							
							USART3_Send_Byte((max_MEP%100)/10+0X30);
							USART3_Send_Byte(max_MEP%10+0X30);
							Tjc_End();							
						}
						h_pef=GetRespStatePeakFlow();
						    
            Send_data(Whoo_hoo, 1);					
					}					
				} else if(0 < uHuXiDirection) {

					for(i=0;i<10;i++){
						
						if(train_level == (i + 1)) {
							W25QXX_Read(W25QXX_Temp_2,2097800 + 90 + i*9,9);
							pressure_coeff = W25QXX_Temp_2[0]*0.01 + W25QXX_Temp_2[1]*1.00;
							pressure_coeff_1 = W25QXX_Temp_2[2]*0.01 + W25QXX_Temp_2[3]*1.00 + W25QXX_Temp_2[4]*100.00 + W25QXX_Temp_2[5]*10000.00 + W25QXX_Temp_2[6]*1000000.00 + W25QXX_Temp_2[7]*100000000.00 + W25QXX_Temp_2[8]*10000000000.00;
							MIP = pressure_coeff_1*pow(period_now, -pressure_coeff);
							break;
						}
						
					}

					if(readAge[0]==0xc4)
					{
						relative_MIP = (MIP*100.0/(120 - 0.41*readAge[1]))*(5.0/train_level);
					}	
					else if(readAge[0]==0xc5)
					{
						relative_MIP = (MIP*100.0/(108 - 0.61*readAge[1]))*(5.0/train_level);
					}	
					
					if(last_MIP < MIP) {
						last_MIP = MIP;					
						test_MIP_control ++;						
					}
					
					if(MIP < 3) {						
						last_MIP = 0;						
						test_MIP_control = 0;						
					}

					if(2 == test_MIP_control) {					
						test_MIP_control = 0;						
						current_test_max_MIP = MIP;						
						score_MIP = relative_MIP;
						
					}


					if(score_MIP <= relative_MIP) {						
						score_MIP = relative_MIP;
					}
					
					if(current_test_max_MIP <= MIP) {						
						current_test_max_MIP = MIP;
					}
					
					if(max_MIP < current_test_max_MIP) {						
						max_MIP = current_test_max_MIP;						
					}
				
					if(Automatic_shutdown < 10 && send_uart_count >= 5){
						
						send_uart_count = 0;
					
						if(MIP < 100) {
							
							USART3_Send_Text("呼吸训练.n29.val=");		
							USART3_Send_Byte(0+0x30); 				
							USART3_Send_Byte(MIP/10+0X30); 			
							USART3_Send_Byte(MIP%10+0X30); 	
							Tjc_End();  	

						} else if((MIP>=100)&&(MIP<1000)) {
							
							USART3_Send_Text("呼吸训练.n29.val=");
							USART3_Send_Byte(MIP/100+0X30); 							
							USART3_Send_Byte((MIP%100)/10+0X30); 			
							USART3_Send_Byte(MIP%10+0X30); 	
							Tjc_End();  

						}

						if(relative_MIP < 100) {

							USART3_Send_Text("j2.val=");		 
							USART3_Send_Byte(0+0x30); 				
							USART3_Send_Byte(relative_MIP/10+0X30); 			
							USART3_Send_Byte(relative_MIP%10+0X30); 	
							Tjc_End();
							
							USART3_Send_Text("呼吸训练.n1.val=");		
							USART3_Send_Byte(0+0x30); 				
							USART3_Send_Byte(score_MIP/10+0X30); 			
							USART3_Send_Byte(score_MIP%10+0X30); 	
							Tjc_End();
							
						} else if((relative_MIP>=100)&&(relative_MIP<1000)) {

							USART3_Send_Text("j2.val=100");
							Tjc_End();  
							
							USART3_Send_Text("呼吸训练.n1.val=100");	
							Tjc_End();  
							
						}
						
						if(current_test_max_MIP < 100) {

							USART3_Send_Text("呼吸训练.n31.val=");		 
							USART3_Send_Byte(0+0x30); 				
							USART3_Send_Byte(current_test_max_MIP/10+0X30); 			
							USART3_Send_Byte(current_test_max_MIP%10+0X30); 	
							Tjc_End();  	
							
						} else if((current_test_max_MIP>=100)&&(current_test_max_MIP<1000)) {

							USART3_Send_Text("呼吸训练.n31.val=");
							USART3_Send_Byte(current_test_max_MIP/100+0X30); 							
							USART3_Send_Byte((current_test_max_MIP%100)/10+0X30); 			
							USART3_Send_Byte(current_test_max_MIP%10+0X30); 	
							Tjc_End();  
							
						}
						
						if(max_MIP < 100) {

							USART3_Send_Text("呼吸训练.n33.val=");		 
							USART3_Send_Byte(0+0x30); 				
							USART3_Send_Byte(max_MIP/10+0X30); 			
							USART3_Send_Byte(max_MIP%10+0X30); 	
							Tjc_End();  	
							
						} else if((max_MIP>=100)&&(max_MIP<1000)) {

							USART3_Send_Text("呼吸训练.n33.val=");
							USART3_Send_Byte(max_MIP/100+0X30); 							
							USART3_Send_Byte((max_MIP%100)/10+0X30);
							USART3_Send_Byte(max_MIP%10+0X30); 	
							Tjc_End();  							
						}				                   
             Send_data(Whoo_hoo, 2);						
					}
				}
			}		
	}	
}			

//////////////延时2分自动进入待机状态///////////////
//Automatic_shutdown工作时清零,如果在一定时间内不清零,就进入
//低功耗摸式。
////////////////////////////////////////////////////
void TIM1_UP_IRQHandler(void)
{  
  if(TIM_GetITStatus(TIM1,TIM_IT_Update)!= RESET)     //检查中断是否发生
  {  	
		Automatic_shutdown++;
	  if(Automatic_shutdown>=1200)                       //2分钟                                                		
      Sys_Enter_Standby();	                          //进入待机模式	
    if(0==Automatic_shutdown%5)                       //5秒刷新一次电池电压
		   Battery_pic();                  	     			
  }
  TIM_ClearITPendingBit(TIM1,TIM_FLAG_Update);        //清除中断标志位			
	if(GPIO_ReadInputDataBit(GPIOB,GPIO_Pin_7)&&(0==Charging)) 
		Charging=1;                                                    //充电时标志位置1
	else if(!GPIO_ReadInputDataBit(GPIOB,GPIO_Pin_7)&&(2==Charging)) //没充电     
	{
    __set_FAULTMASK(1);                                  //软件复位
    NVIC_SystemReset();         		
  }
  ChargingaaDisplay(); 	
//EXTI_ClearFlag(EXTI_Line7); 		
//PWR_EnterSTOPMode(PWR_Regulator_LowPower,PWR_STOPEntry_WFE);      //停止模式	 YJ33=1;  
//PWR_EnterSleepMode(uint8_t PWR_SLEEPEntry); //睡眠模式            //进入睡眠模式			
 //}      
}
 
void ChargingaaDisplay(void)                                         //充电显示
{	
	static uint8_t i;
  if(1==Charging)
	{
  	 USART3_Send_Text("page 充电");                   
     Tjc_End();
     Charging=2;
  } 
	if(2==Charging)
	{	
     float adc_Value;
	   adc_Value=Battery_adc(); 			
		 if(adc_Value<=4.25f)
		 {
			 USART3_Send_Text("充电.t0.txt=\"充电中.\"");      
			 Tjc_End(); 
			 delay_ms(1000);
			 
			 USART3_Send_Text("充电.t0.txt=\"充电中..\"");   
			 Tjc_End(); 
			 delay_ms(1000);
			 
			 USART3_Send_Text("充电.t0.txt=\"充电中...\"");      
			 Tjc_End(); 
			 delay_ms(1000);
			 Automatic_shutdown=0; 
			 i++;
			 if(i>40)
			 {  
				 Sys_Enter_Standby();	        //进入待机模式	   				 		 
			 }
     }
     else
     {  
			  USART3_Send_Text("充电.t0.txt=\" 充电满\"");
			  Tjc_End(); 
			  LED3=1; 
        Automatic_shutdown=0;
     }			     	  
	} 
}

void Flow_rate(void) 			                           //呼吸流速
{	                              				                                  
	h_pef=GetRespStatePeakFlow();		
	if(h_pef<100)
  {		
		USART3_Send_Text("n9.val="); 	
		USART3_Send_Byte(0+0X30);
		Tjc_End();
		USART3_Send_Text("n8.val="); 	
		USART3_Send_Byte(h_pef/10+0X30);
		USART3_Send_Byte(h_pef%10+0X30);	
		Tjc_End();
	}
  if(h_pef>=100)
  {		
		USART3_Send_Text("n9.val="); 	
		USART3_Send_Byte(h_pef/100+0X30);
		Tjc_End();
		USART3_Send_Text("n8.val="); 	
		USART3_Send_Byte(((h_pef%100)/10)+0X30);
		USART3_Send_Byte(h_pef%10+0X30);	
		Tjc_End();
	}  	
}		   									 

u16 Absorptivity(u8 i, float k)                                   //呼吸率
{ 	
  float temp;
  u8 c=0;	
  temp=i/10.0;   
	
	if(temp>0.00000f||temp<0.00000f)
	{
	  c=60*k/temp;
	}
	else ////temp is not zero
	{
	  c=20;
	}
  	
  Automatic_shutdown=0;	
  return c;	
}	

/////////////////////////////////
//     定时器2延时初始化程序 
/////////////////////////////////
void TIM2_Init(u16 arr,u16 psc)
{
	 TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
	 NVIC_InitTypeDef NVIC_InitStructure;
	 RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);
	 TIM_DeInit(TIM2);   
	 TIM_TimeBaseStructure.TIM_Period = arr;                             //重装载值    
	 TIM_TimeBaseStructure.TIM_Prescaler = psc;                          //预分频值
	 TIM_TimeBaseStructure.TIM_ClockDivision =0x0;  
	 TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;
	 TIM_TimeBaseInit(TIM2, &TIM_TimeBaseStructure);
	 //TIM_ClearFlag(TIM2, TIM_FLAG_Update);
	 TIM_ITConfig(TIM2, TIM_IT_Update, ENABLE);
	 TIM_ARRPreloadConfig(TIM2, ENABLE);	                              //自动重装载
	 TIM_Cmd(TIM2, ENABLE);
	 TIM_ITConfig(TIM2,TIM_IT_Update,ENABLE);                           //使能中断
	 NVIC_InitStructure.NVIC_IRQChannel = TIM2_IRQn;                    //
	 NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 3;
	 NVIC_InitStructure.NVIC_IRQChannelSubPriority = 3;
	 NVIC_InitStructure.NVIC_IRQChannelCmd=ENABLE;
	 NVIC_Init(&NVIC_InitStructure);	 
}

//////////////////////////////////////////// 
// 检测2路红外输入检测，下降沿触发   
////////////////////////////////////////////
void EXIC_Init(void)   
  {
   GPIO_InitTypeDef GPIO_InitStructure;
   EXTI_InitTypeDef EXTI_InitStructure;
   NVIC_InitTypeDef NVIC_InitStructure;
   RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA|RCC_APB2Periph_AFIO,ENABLE);
 /*--------------------------光路1---------------------*/
   GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6|GPIO_Pin_7;
   GPIO_InitStructure.GPIO_Mode =GPIO_Mode_IN_FLOATING;            //浮空输入模式 
	 GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;     
   GPIO_Init(GPIOA,&GPIO_InitStructure);	 
 /*---------------------------------------------------------*/	  	 	
	 GPIO_EXTILineConfig(GPIO_PortSourceGPIOA,GPIO_PinSource6);    //PA6和PA7 
	 //GPIO_EXTILineConfig(GPIO_PortSourceGPIOB,GPIO_PinSource7);
	 EXTI_InitStructure.EXTI_Line = EXTI_Line6;//|EXTI_Line7;     //中断线标号  
   EXTI_InitStructure.EXTI_Mode = EXTI_Mode_Interrupt;          //中断模式
   EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Rising;       //上升沿触发
   EXTI_InitStructure.EXTI_LineCmd = ENABLE;                    //启动中断
   EXTI_Init(&EXTI_InitStructure);                                 
   NVIC_InitStructure.NVIC_IRQChannel=EXTI9_5_IRQn;                           
   NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;
   NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0; 
   NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
   NVIC_Init(&NVIC_InitStructure);   
}

/*-----------------外部中断---------------------*/

void EXTI9_5_IRQHandler(void)
{	 
  if(EXTI_GetITStatus(EXTI_Line6)!=RESET)             //判断某线上是否有中断发生  
  {     		
		
		if(GPIO_ReadInputDataBit(GPIOA,GPIO_Pin_7))   {  //反
			
				giu++;
				uHuXiDirection++;  
				Against1++;			
		} 				
		else
		{			
				giu++;
				uHuXiDirection=0;	
				Against1--;			
		}
		
    if(0==Whoo_hoo)                                     
		{ 		
			if(giu==5)                                      // 
			{ 
				StartMeasure();                        					 
//				EXTI->IMR&=~(EXTI_Line6);     //关闭外部中断
			}     			
		}
    else if(1==Whoo_hoo)   
		{	
			Automatic_shutdown=0; 
			if(giu==5)                                      // 
			{ 
				StartMeasure();                        					 
//				EXTI->IMR&=~(EXTI_Line6);     //关闭外部中断
			} 			
    }
		else if(2==Whoo_hoo)   
		{	
			Automatic_shutdown=0; 
			if(giu==5)                                      // 
			{ 
				StartMeasure();                        					 
//				EXTI->IMR&=~(EXTI_Line6);     //关闭外部中断
			} 			
    }		
	 } 
	 EXTI_ClearITPendingBit(EXTI_Line6);          //清除某线上的中断  	
}
