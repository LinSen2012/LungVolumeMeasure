#include "key.h"
#include "delay.h"
#include "sys.h"
#include "usart.h"
#include "fvc.h"
#include "Adc.h"
#include "wkup.h"
#include "Sample.h"
#include "w25q128.h"

/////////////////////////////////////
u8 pagex; 
u8 win_1=1;                                   //??????   

u8 win_4=1;                                   //??????
u8 win_7=1;
u8 win_1_1=1;

u8 win_4_1=1; 
u8 win_6_1=1;

u8 win_6_1_3=1;
u8 win_7_1_1;
u8 win_7_1_2=0;

extern u16 giu;		
extern u8 ceshi_on;
extern u8 Whoo_hoo;
extern u8 Done;
extern u16 Automatic_shutdown;
extern u8 Serial_number_p;

extern u8 Screen_data[20]; 
extern u8 USART3_RX_STA;

extern u8 train_level;

extern u16 fvc_bak;
extern u16 pef_bak;                                    		

//#define LungDeviceTypeX (1)
//#define LungDeviceTypeP (2)
#define LungDeviceTypeT (3)
/////////////////////////////////////

extern int Against1;
extern uint16_t MEP,relative_MEP,score_MEP,last_MEP,current_test_max_MEP,max_MEP;

extern uint16_t MIP,relative_MIP,score_MIP,last_MIP,current_test_max_MIP,max_MIP;
extern u8 test_MEP_control, test_MIP_control;
extern float period_now;
extern bool s_bMeasureFinished, s_bUserStartMeasure;
extern uint16_t g_ui16CalibCoeff;
 //0=发送测量数据到上位机，1=不发送 
u8 Record_number=0;         //历史记录号 
u8 info_n=1; 
u8 monitor_page=0;
u8 readAge[2];
uint8_t Q4Array[8][2]={0};

void Q4ConWacth(uint8_t i,char val)
{
 if(i<8)
 {	 
	 if(val==0)
	 {
	   Q4Array[i][0]++;
	 }
	 else{
	   Q4Array[i][1]++;
	 }	 
 }
}


/////////////////////////////////////
/* 按键和其它控制位初始化 */
void key_Init(void)   
{
   GPIO_InitTypeDef GPIO_InitStructure;  
   RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA|RCC_APB2Periph_GPIOB,ENABLE); 	 
	 RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO,ENABLE);     
   GPIO_PinRemapConfig(GPIO_Remap_SWJ_JTAGDisable,ENABLE);	
   GPIO_InitStructure.GPIO_Pin= GPIO_Pin_3|GPIO_Pin_4|GPIO_Pin_5|GPIO_Pin_7;    //KEY2-KEY4,检测充电，浮空输入模式 
   GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;   
   GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;      
   GPIO_Init(GPIOB, &GPIO_InitStructure);     
 /*--------------------YJ33,SW2,SW1,MLT_05---------------------*/	 
   GPIO_InitStructure.GPIO_Pin = GPIO_Pin_8|GPIO_Pin_1|GPIO_Pin_2|GPIO_Pin_6;          
   GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;                             //推挽输出       
   GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;     
   GPIO_Init(GPIOB,&GPIO_InitStructure);		
 /*-----------Q4_CON,END_LED,SOUNDS,PS3120A-----------------------------*/
   GPIO_InitStructure.GPIO_Pin =GPIO_Pin_4|GPIO_Pin_5|GPIO_Pin_11|GPIO_Pin_12;     
   GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP ;                            //推挽输出        
   GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz;     
   GPIO_Init(GPIOA, &GPIO_InitStructure);
   /////////////////////////////////////	
 /*------------------------蓝牙连接端口---------------------------*/            //输入 
	 GPIO_InitStructure.GPIO_Pin = GPIO_Pin_8;     
   GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;                        //GPIO_Mode_IPU;                         
   GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz;     
   GPIO_Init(GPIOA, &GPIO_InitStructure);  
} 

void KEY_Scan(void)
{	 	
	if(KEY2==0)   
	{		                             
		while(!KEY2);
    Automatic_shutdown=0;
    KEY_Down();   				
	}
  else if(KEY3==0)
  {
		while(!KEY3);
		Automatic_shutdown=0;
    KEY_up();    
  }
  else if(KEY4==0)                //判断按下的键有没有释放，若是一直按着，没有释放，就是长按，若是释放了，就是短按
  {	
	  Automatic_shutdown=0;  			
		delay_ms(10); 
    while(!KEY4)
		{
			delay_ms(20); 
		  if(Automatic_shutdown>=2)     //长按
		  {
        pagex=1;                                   
	      win_1=1;
        goto P1;				
      }
    }			
 P1:KEY_ok();     	  
  }	
}
#if defined LungDeviceTypeX
void KEY_up(void)                                                     
{	
  	if(pagex==1)                                 //第一页
		{				      	
			if(win_1==4)
			{		
				USART3_Send_Text("click b3,0");        		
				Tjc_End(); 			    
				USART3_Send_Text("click b0,1");        		
				Tjc_End(); 	
				win_1=1;          								
			}   		
			
		}
	///////////////////////////////////////////////////////		
		if(pagex==2)                                //设置界面                                
		{				      	    
			if(win_1_1==5)
			{
				USART3_Send_Text("click b4,0"); 
				Tjc_End(); 
				USART3_Send_Text("click b3,1"); 
				Tjc_End(); 
				win_1_1=4;				
			}      
			else if(win_1_1==4)			
			{
				USART3_Send_Text("click b3,0"); 
				Tjc_End(); 
				USART3_Send_Text("click b2,1"); 
				Tjc_End(); 
				win_1_1=3;				
			}			
			else if(win_1_1==3)			
			{
				USART3_Send_Text("click b2,0"); 
				Tjc_End(); 
				USART3_Send_Text("click b1,1"); 
				Tjc_End();  
				win_1_1=2;				
			} 
			else if(win_1_1==2)			
			{
				USART3_Send_Text("click b1,0"); 
				Tjc_End(); 
				USART3_Send_Text("click b0,1"); 
				Tjc_End();  
				win_1_1=1;				
			} 
		}	
	//////////////////////////////////////////
    if(pagex==4)                                      //校准界面
    {						 
       if(win_4_1==5)
			 {				 
				 USART3_Send_Text("click b4,0"); 
    	   Tjc_End(); 
		     USART3_Send_Text("click b3,1"); 
    	   Tjc_End(); 
         win_4_1=4;			 
			 }
       else if(win_4_1==4)
			 {
				 USART3_Send_Text("click b3,0"); 
    	   Tjc_End(); 
		     USART3_Send_Text("click b2,1"); 
    	   Tjc_End(); 
         win_4_1=3;			        				 
       }
			 else if(win_4_1==3)
			 {
				 USART3_Send_Text("click b2,0"); 
    	   Tjc_End(); 
		     USART3_Send_Text("click b1,1"); 
    	   Tjc_End(); 
         win_4_1=2;			        				 
       }
			 else if(win_4_1==2)
			 {
				 USART3_Send_Text("click b1,0"); 
    	   Tjc_End(); 
		     USART3_Send_Text("click b0,1"); 
    	   Tjc_End(); 
         win_4_1=1;			        				 
       }			 
    }		
    //////////////////////////////////////		
    if(pagex==6) 
    {		   
			 if(win_6_1==4)
			 {
				 USART3_Send_Text("click b3,0");      
				 Tjc_End();						       
				 USART3_Send_Text("click b2,1");   
				 Tjc_End();
				 win_6_1=3;				
			 }
			 else if(win_6_1==3)
			 {
				 USART3_Send_Text("click b2,0");      
				 Tjc_End();						       
				 USART3_Send_Text("click b1,1");   
				 Tjc_End();
				 win_6_1=2;			 
			}
			 else if(win_6_1==4)
			 {
				USART3_Send_Text("click b1,0");      
				Tjc_End();						       
				USART3_Send_Text("click b0,1");   
				Tjc_End();
				win_6_1=3;			        				 
			}       			                 		 		    		
    }	
		if(pagex==7) 
    {	
      USART3_Send_Text("click b4,1"); 
      Tjc_End(); 
		  USART3_Send_Text("click b5,0");   
      Tjc_End(); 
		  win_7=1;
      return; 		 					
	  }
		if(pagex==8)    
    { 
		  USART3_Send_Text("历史记录.b1.bco=");
    	Tjc_data5(33808); 
	    USART3_Send_Text("历史记录.b0.bco=");
      Tjc_data4(2016); 
      win_6_1_3=1;		
    }

	if(pagex==16)
	{		
			USART3_Send_Text("page 主菜单");            //退出 
			Tjc_End();
			USART3_Send_Text("click b0,1");       
			Tjc_End();
			Battery_pic();
			pagex=1;      
			win_1=1;

			Serial_number(Serial_number_p);            //病历号    
			delay_ms(500);		

	}	

  if(pagex==19)
  {
    USART3_Send_Text("page 主菜单");             //退出 
		Tjc_End();
		delay_ms(50);
		USART3_Send_Text("click b1,1");             //呼吸监测退出	  
  	Tjc_End();
                               	
		Battery_pic();
		Whoo_hoo=3;		    		
    pagex=1;
		win_1=2;
		Q4_CON=1;	 			                            //关闭涡轮风扇 
		
		Serial_number(Serial_number_p);             //病历号    	
    TIM_Cmd(TIM4,DISABLE);
    TIM_Cmd(TIM3,DISABLE);	 		
		TIM_Cmd(TIM2,DISABLE);
		EXTI->IMR&=~(EXTI_Line6); 
		delay_ms(500);
		return;  	
  }
	
	if(pagex==21)
	{
		USART3_Send_Text("page 主菜单");             //退出 
		Tjc_End();
		delay_ms(50);
		USART3_Send_Text("click b2,1");             
		Tjc_End();		                          	
		Battery_pic();
		Whoo_hoo=3;		    		
		pagex=1;
		win_1=3;
		Q4_CON=1;	 			                            //关闭涡轮风扇 
		Serial_number(Serial_number_p);             //病历号    	
		TIM_Cmd(TIM4,DISABLE);
		TIM_Cmd(TIM3,DISABLE);
		TIM_Cmd(TIM2,DISABLE);	
		EXTI->IMR&=~(EXTI_Line6); 
		delay_ms(500);
		return;  	
	}	
	 
 }		
///////////////////////////////////////////////////////////	
void KEY_Down(void)
{
		if(pagex==1)                                   //第一页
		{				      	
			if(win_1==1)                                 
			{
					USART3_Send_Text("click b0,0");        		
					Tjc_End(); 			    
					USART3_Send_Text("click b3,1");        		
					Tjc_End(); 	
					win_1=4;
			}
		}		
//////////////////////////////////////         
			if(pagex==2)                                       
			{ 
				
				if(win_1_1==0)
				{		  
					USART3_Send_Text("click b5,0"); 
					Tjc_End(); 
					USART3_Send_Text("click b0,1"); 
					Tjc_End(); 
					win_1_1=1;				
				}
				else if(win_1_1==1)
				{		  
					USART3_Send_Text("click b0,0"); 
					Tjc_End(); 
					USART3_Send_Text("click b1,1"); 
					Tjc_End(); 
					win_1_1=2;				
				}
				else if(win_1_1==2)
				{
					USART3_Send_Text("click b1,0"); 
					Tjc_End(); 
					USART3_Send_Text("click b2,1"); 
					Tjc_End(); 
					win_1_1=3;				
				}	
				else if(win_1_1==3)			
				{
					USART3_Send_Text("click b2,0"); 
					Tjc_End(); 
					USART3_Send_Text("click b3,1"); 
					Tjc_End(); 
					win_1_1=4;				
				}   
				else if(win_1_1==4)			
				{
					USART3_Send_Text("click b3,0"); 
					Tjc_End(); 
					USART3_Send_Text("click b4,1"); 
					Tjc_End(); 
					win_1_1=5;				
				}   
				
			}
			if(pagex==4)                                 //定标选择
			{
				if(win_4_1==1)        
				{         
					USART3_Send_Text("click b0,0"); 
					Tjc_End(); 
					USART3_Send_Text("click b1,1"); 
					Tjc_End(); 
					win_4_1=2; 
					return;  				
				}
				else if(win_4_1==2)
				{
					USART3_Send_Text("click b1,0"); 
					Tjc_End(); 
					USART3_Send_Text("click b2,1"); 
					Tjc_End(); 
					win_4_1=3;			
					return;  				
				} 
				else if(win_4_1==3)
				{
					USART3_Send_Text("click b2,0"); 
					Tjc_End(); 
					USART3_Send_Text("click b3,1"); 
					Tjc_End(); 
					win_4_1=4;			
					return;  				
				} 
				else if(win_4_1==4)
				{
					USART3_Send_Text("click b3,0"); 
					Tjc_End(); 
					USART3_Send_Text("click b4,1"); 
					Tjc_End(); 
					win_4_1=5;			
					return;  				
				} 
			}
	    //////////////////////////////////////////
			if(pagex==6)  
			{
				if(win_6_1==1) 
				{    
					USART3_Send_Text("click b0,0");      
					Tjc_End();						       
					USART3_Send_Text("click b1,1");   
					Tjc_End();
					win_6_1=2;				
				}
				else if(win_6_1==2)
				{
					USART3_Send_Text("click b1,0");      
					Tjc_End();						       
					USART3_Send_Text("click b2,1");   
					Tjc_End();
					win_6_1=3;				
				}
				else if(win_6_1==3)			
				{
					USART3_Send_Text("click b2,0");      
					Tjc_End();						       
					USART3_Send_Text("click b3,1");   
					Tjc_End();
					win_6_1=4;				    				      			    		
				}
			}
			//////////////////////////////
			if(pagex==7)  
			{
				USART3_Send_Text("click b4,0"); 
				Tjc_End(); 
				USART3_Send_Text("click b5,1"); 
				Tjc_End(); 
				win_7=2;
				return; 		
				
			}
	//////////////////////////////
			if(pagex==8)    
			{ 
				USART3_Send_Text("历史记录.b0.bco=");
				Tjc_data5(33808); 
				USART3_Send_Text("历史记录.b1.bco=");
				Tjc_data4(2016); 
				win_6_1_3=2;		
			}
		
			
		if(pagex==16)
		{
          
				u16 i;		
				i=GetMeasurelen();              	                                  			
				if(i<350)                                   //小于7秒		 
				{	
					if((pef_bak<=400)&&(fvc_bak<400))
					{	
						USART3_Send_Text("page 曲线3");                  
						Tjc_End();      				
						
						if(Against1 > 0) {
							
							USART3_Send_Text("曲线3.t0.txt=\"吸 V-T\"");
							Tjc_End();  
							
						} else if(0 >= Against1) {
							
							USART3_Send_Text("曲线3.t0.txt=\"呼 V-T\"");
							Tjc_End(); 
							
						}
				
						Draw_line_FV(200,400,120,400);  
						Draw_line_VT(120,400,0.7); 	
					}   
					else if(((pef_bak>400)&&(pef_bak<=1000))&&(fvc_bak<=400))
					{	
						 USART3_Send_Text("page 曲线6");                  
						 Tjc_End();                                                        
						
						if(Against1 > 0) {
							
							USART3_Send_Text("曲线6.t0.txt=\"吸 V-T\"");
							Tjc_End();  
							
						} else if(0 >= Against1) {
							
							USART3_Send_Text("曲线6.t0.txt=\"呼 V-T\"");
							Tjc_End(); 
							
						}
				
						 Draw_line_FV(200,400,125,1000);                   
						 Draw_line_VT(120,400,1);  							 
					}
					else if(((pef_bak>1000)&&(pef_bak<=1500))&&(fvc_bak<=400))
					{	
						 USART3_Send_Text("page 曲线7");                  
						 Tjc_End();                                                        
						
							if(Against1 > 0) {
								
								USART3_Send_Text("曲线7.t0.txt=\"吸 V-T\"");
								Tjc_End();  
								
							} else if(0 >= Against1) {
								
								USART3_Send_Text("曲线7.t0.txt=\"呼 V-T\"");
								Tjc_End(); 
								
							}
							
						 Draw_line_FV(200,400,125,1500);                   
						 Draw_line_VT(120,400,1);  							 
					}
					else if(((pef_bak>400)&&(pef_bak<=1000))&&(fvc_bak<=600))
					{
						 USART3_Send_Text("page 曲线8");                  
						 Tjc_End();                                                        
						
							if(Against1 > 0) {
								
								USART3_Send_Text("曲线8.t0.txt=\"吸 V-T\"");
								Tjc_End();  
								
							} else if(0 >= Against1) {
								
								USART3_Send_Text("曲线8.t0.txt=\"呼 V-T\"");
								Tjc_End(); 
								
							}
							
						 Draw_line_FV(200,800,125,1000);                   
						 Draw_line_VT(120,800,0.7);  			   			
					}				
					else if((pef_bak<=500)&&((fvc_bak>400)&&(fvc_bak<=800)))
					{
						 USART3_Send_Text("page 曲线10");                  
						 Tjc_End(); 
						
							if(Against1 > 0) {
								
								USART3_Send_Text("曲线10.t0.txt=\"吸 V-T\"");
								Tjc_End();  
								
							} else if(0 >= Against1) {
								
								USART3_Send_Text("曲线10.t0.txt=\"呼 V-T\"");
								Tjc_End(); 
								
							}
							
						 Draw_line_FV(200,800,125,500);                   
						 Draw_line_VT(120,800,0.7);  						
					}		
					else if((pef_bak<=500)&&((fvc_bak>800)&&(fvc_bak<=1200)))      			
					{   
						 USART3_Send_Text("page 曲线11");                  
						 Tjc_End(); 
						
							if(Against1 > 0) {
								
								USART3_Send_Text("曲线11.t0.txt=\"吸 V-T\"");
								Tjc_End();  
								
							} else if(0 >= Against1) {
								
								USART3_Send_Text("曲线11.t0.txt=\"呼 V-T\"");
								Tjc_End(); 
								
							}
							
						 Draw_line_FV(204,1200,125,500);                    
						 Draw_line_VT(120,1200,0.56);  									
					}			
					else if(((pef_bak>400)&&(pef_bak<=600))&&((fvc_bak>400)&&(fvc_bak<=1200)))    
					{
						 USART3_Send_Text("page 曲线5");                  
						 Tjc_End(); 
						
							if(Against1 > 0) {
								
								USART3_Send_Text("曲线5.t0.txt=\"吸 V-T\"");
								Tjc_End();  
								
							} else if(0 >= Against1) {
								
								USART3_Send_Text("曲线5.t0.txt=\"呼 V-T\"");
								Tjc_End(); 
								
							}
							
						 Draw_line_FV(204,1200,120,1600);                  
						 Draw_line_VT(120,1200,0.7);  
					}
					else if((pef_bak<=400)&&(fvc_bak>1000)&&(fvc_bak<=1500))      			
					{   
						 USART3_Send_Text("page 曲线11");                  
						 Tjc_End(); 
						
							if(Against1 > 0) {
								
								USART3_Send_Text("曲线11.t0.txt=\"吸 V-T\"");
								Tjc_End();  
								
							} else if(0 >= Against1) {
								
								USART3_Send_Text("曲线11.t0.txt=\"呼 V-T\"");
								Tjc_End(); 
								
							}
							
						 Draw_line_FV(204,1200,125,500);                    
						 Draw_line_VT(120,1200,0.56);  											
					}
					else if(((pef_bak>600)&&(pef_bak<=1000))&&(fvc_bak<=600))    
					{
						 USART3_Send_Text("page 曲线8");                  
						 Tjc_End(); 
						
							if(Against1 > 0) {
								
								USART3_Send_Text("曲线8.t0.txt=\"吸 V-T\"");
								Tjc_End();  
								
							} else if(0 >= Against1) {
								
								USART3_Send_Text("曲线8.t0.txt=\"呼 V-T\"");
								Tjc_End(); 
								
							}
							
						 Draw_line_FV(200,800,125,1000);                   
						 Draw_line_VT(120,800,0.7);  
					}
					else
					{
						 USART3_Send_Text("page 曲线5");                  
						 Tjc_End(); 
						
							if(Against1 > 0) {
								
								USART3_Send_Text("曲线5.t0.txt=\"吸 V-T\"");
								Tjc_End();  
								
							} else if(0 >= Against1) {
								
								USART3_Send_Text("曲线5.t0.txt=\"呼 V-T\"");
								Tjc_End(); 
								
							}
							
						 Draw_line_FV(204,1200,120,1600);                  
						 Draw_line_VT(120,1200,0.7);  
					}	
				}
				else if(i>=350)             
				{
					 if(fvc_bak<=1200)
					 { 
						 USART3_Send_Text("page 曲线12");                  
						 Tjc_End(); 
						
							if(Against1 > 0) {
								
								USART3_Send_Text("曲线12.t0.txt=\"吸 V-T\"");
								Tjc_End();  
								
							} else if(0 >= Against1) {
								
								USART3_Send_Text("曲线12.t0.txt=\"呼 V-T\"");
								Tjc_End(); 
								
							}
							
						 Draw_line_FV(204,1200,125,500);                  
						 Draw_line_VT(120,1200,0.4);
					 }
					 else
					 {
							USART3_Send_Text("page 曲线13");                  
							Tjc_End(); 
						
							if(Against1 > 0) {
								
								USART3_Send_Text("曲线13.t0.txt=\"吸 V-T\"");
								Tjc_End();  
								
							} else if(0 >= Against1) {
								
								USART3_Send_Text("曲线13.t0.txt=\"呼 V-T\"");
								Tjc_End(); 
								
							}
							
							Draw_line_FV(240,1500,125,500);                  
							Draw_line_VT(125,1500,0.27);  	  
					 }
				}
			
				while(1)	               //上一页	
				{ 				
					if(KEY3==0)   
					{		                             
						while(!KEY3);         
						win_7_1_1=1;										
						USART3_Send_Text("click b0,1"); 
						Tjc_End();
						Serial_number(Serial_number_p);				
						fvc_Changeover();  					
						break;	 							            				
					}
				}

		}	
		

			


}			
 

#endif
#if defined LungDeviceTypeP
void KEY_up(void)                                                     
{	
  	if(pagex==1)                                 //第一页
		{				      	
			if(win_1==4)
			{		
				USART3_Send_Text("click b3,0");        		
				Tjc_End(); 			    
				USART3_Send_Text("click b1,1");        		
				Tjc_End(); 	
				win_1=2;          								
			}

			else if(win_1==2)
			{
				USART3_Send_Text("click b1,0");        		
				Tjc_End(); 			    
				USART3_Send_Text("click b0,1");        		
				Tjc_End(); 	
				win_1=1;          								
			}				
		}
	///////////////////////////////////////////////////////		
		if(pagex==2)                                //设置界面                                
		{				      	    
			if(win_1_1==5)
			{
				USART3_Send_Text("click b4,0"); 
				Tjc_End(); 
				USART3_Send_Text("click b3,1"); 
				Tjc_End(); 
				win_1_1=4;				
			}      
			else if(win_1_1==4)			
			{
				USART3_Send_Text("click b3,0"); 
				Tjc_End(); 
				USART3_Send_Text("click b2,1"); 
				Tjc_End(); 
				win_1_1=3;				
			}			
			else if(win_1_1==3)			
			{
				USART3_Send_Text("click b2,0"); 
				Tjc_End(); 
				USART3_Send_Text("click b1,1"); 
				Tjc_End();  
				win_1_1=2;				
			} 
			else if(win_1_1==2)			
			{
				USART3_Send_Text("click b1,0"); 
				Tjc_End(); 
				USART3_Send_Text("click b0,1"); 
				Tjc_End();  
				win_1_1=1;				
			} 
		}	
	//////////////////////////////////////////
    if(pagex==4)                                      //校准界面
    {						 
       if(win_4_1==5)
			 {				 
				 USART3_Send_Text("click b4,0"); 
    	   Tjc_End(); 
		     USART3_Send_Text("click b3,1"); 
    	   Tjc_End(); 
         win_4_1=4;			 
			 }
       else if(win_4_1==4)
			 {
				 USART3_Send_Text("click b3,0"); 
    	   Tjc_End(); 
		     USART3_Send_Text("click b2,1"); 
    	   Tjc_End(); 
         win_4_1=3;			        				 
       }
			 else if(win_4_1==3)
			 {
				 USART3_Send_Text("click b2,0"); 
    	   Tjc_End(); 
		     USART3_Send_Text("click b1,1"); 
    	   Tjc_End(); 
         win_4_1=2;			        				 
       }
			 else if(win_4_1==2)
			 {
				 USART3_Send_Text("click b1,0"); 
    	   Tjc_End(); 
		     USART3_Send_Text("click b0,1"); 
    	   Tjc_End(); 
         win_4_1=1;			        				 
       }			 
    }		
    //////////////////////////////////////		
    if(pagex==6) 
    {		   
			 if(win_6_1==4)
			 {
				 USART3_Send_Text("click b3,0");      
				 Tjc_End();						       
				 USART3_Send_Text("click b2,1");   
				 Tjc_End();
				 win_6_1=3;				
			 }
			 else if(win_6_1==3)
			 {
				 USART3_Send_Text("click b2,0");      
				 Tjc_End();						       
				 USART3_Send_Text("click b1,1");   
				 Tjc_End();
				 win_6_1=2;			 
			}
			 else if(win_6_1==4)
			 {
				USART3_Send_Text("click b1,0");      
				Tjc_End();						       
				USART3_Send_Text("click b0,1");   
				Tjc_End();
				win_6_1=3;			        				 
			}       			                 		 		    		
    }	
		if(pagex==7) 
    {	
      USART3_Send_Text("click b4,1"); 
      Tjc_End(); 
		  USART3_Send_Text("click b5,0");   
      Tjc_End(); 
		  win_7=1;
      return; 		 					
	  }
		if(pagex==8)    
    { 
		  USART3_Send_Text("历史记录.b1.bco=");
    	Tjc_data5(33808); 
	    USART3_Send_Text("历史记录.b0.bco=");
      Tjc_data4(2016); 
      win_6_1_3=1;		
    }

	if(pagex==16)
	{
		
			USART3_Send_Text("page 主菜单");            //退出 
			Tjc_End();
			USART3_Send_Text("click b0,1");       
			Tjc_End();
			Battery_pic();
			pagex=1;      
			win_1=1;

			Serial_number(Serial_number_p);            //病历号    
			delay_ms(500);		

	}	

  if(pagex==19)
  {
    USART3_Send_Text("page 主菜单");             //退出 
		Tjc_End();
		delay_ms(50);
		USART3_Send_Text("click b1,1");             //呼吸监测退出	  
  	Tjc_End();
                          	
		Battery_pic();
		Whoo_hoo=3;		    		
    pagex=1;
		win_1=2;


		Serial_number(Serial_number_p);             //病历号    	
    TIM_Cmd(TIM4,DISABLE);
    TIM_Cmd(TIM3,DISABLE);	 		
		TIM_Cmd(TIM2,DISABLE);	
		EXTI->IMR&=~(EXTI_Line6); 
		delay_ms(500);
		return;  	
  }
	
	if(pagex==21)
	{
		USART3_Send_Text("page 主菜单");             //退出 
		Tjc_End();
		delay_ms(50);
		USART3_Send_Text("click b2,1");             
		Tjc_End();
		                            	
		Battery_pic();
		Whoo_hoo=3;		    		
		pagex=1;
		win_1=3;
		
		Serial_number(Serial_number_p);             //病历号    	
		TIM_Cmd(TIM4,DISABLE);
		TIM_Cmd(TIM3,DISABLE);	 		
		TIM_Cmd(TIM2,DISABLE);	
		EXTI->IMR&=~(EXTI_Line6); 
		delay_ms(500);
		return;  	
	}	
	 
 }		
///////////////////////////////////////////////////////////	
void KEY_Down(void)
{
		if(pagex==1)                                   //第一页
		{				      	
			if(win_1==1)                                 
			{
				
					USART3_Send_Text("click b0,0");        		
					Tjc_End(); 			    
					USART3_Send_Text("click b1,1");        		
					Tjc_End(); 	
					win_1=2;
			}
			else if(win_1==2)
			{
					USART3_Send_Text("click b1,0");        		
					Tjc_End(); 			    
					USART3_Send_Text("click b3,1");        		
					Tjc_End(); 	
					win_1=4;       				
			}
		}		
//////////////////////////////////////         
			if(pagex==2)                                       
			{ 
				
				if(win_1_1==0)
				{		  
					USART3_Send_Text("click b5,0"); 
					Tjc_End(); 
					USART3_Send_Text("click b0,1"); 
					Tjc_End(); 
					win_1_1=1;				
				}
				else if(win_1_1==1)
				{		  
					USART3_Send_Text("click b0,0"); 
					Tjc_End(); 
					USART3_Send_Text("click b1,1"); 
					Tjc_End(); 
					win_1_1=2;				
				}
				else if(win_1_1==2)
				{
					USART3_Send_Text("click b1,0"); 
					Tjc_End(); 
					USART3_Send_Text("click b2,1"); 
					Tjc_End(); 
					win_1_1=3;				
				}	
				else if(win_1_1==3)			
				{
					USART3_Send_Text("click b2,0"); 
					Tjc_End(); 
					USART3_Send_Text("click b3,1"); 
					Tjc_End(); 
					win_1_1=4;				
				}   
				else if(win_1_1==4)			
				{
					USART3_Send_Text("click b3,0"); 
					Tjc_End(); 
					USART3_Send_Text("click b4,1"); 
					Tjc_End(); 
					win_1_1=5;				
				}   
				
			}
			if(pagex==4)                                 //定标选择
			{
				if(win_4_1==1)        
				{         
					USART3_Send_Text("click b0,0"); 
					Tjc_End(); 
					USART3_Send_Text("click b1,1"); 
					Tjc_End(); 
					win_4_1=2; 
					return;  				
				}
				else if(win_4_1==2)
				{
					USART3_Send_Text("click b1,0"); 
					Tjc_End(); 
					USART3_Send_Text("click b2,1"); 
					Tjc_End(); 
					win_4_1=3;			
					return;  				
				} 
				else if(win_4_1==3)
				{
					USART3_Send_Text("click b2,0"); 
					Tjc_End(); 
					USART3_Send_Text("click b3,1"); 
					Tjc_End(); 
					win_4_1=4;			
					return;  				
				} 
				else if(win_4_1==4)
				{
					USART3_Send_Text("click b3,0"); 
					Tjc_End(); 
					USART3_Send_Text("click b4,1"); 
					Tjc_End(); 
					win_4_1=5;			
					return;  				
				} 
			}
	    //////////////////////////////////////////
			if(pagex==6)  
			{
				if(win_6_1==1) 
				{    
					USART3_Send_Text("click b0,0");      
					Tjc_End();						       
					USART3_Send_Text("click b1,1");   
					Tjc_End();
					win_6_1=2;				
				}
				else if(win_6_1==2)
				{
					USART3_Send_Text("click b1,0");      
					Tjc_End();						       
					USART3_Send_Text("click b2,1");   
					Tjc_End();
					win_6_1=3;				
				}
				else if(win_6_1==3)			
				{
					USART3_Send_Text("click b2,0");      
					Tjc_End();						       
					USART3_Send_Text("click b3,1");   
					Tjc_End();
					win_6_1=4;				    				      			    		
				}
			}
			//////////////////////////////
			if(pagex==7)  
			{
				USART3_Send_Text("click b4,0"); 
				Tjc_End(); 
				USART3_Send_Text("click b5,1"); 
				Tjc_End(); 
				win_7=2;
				return; 		
	
			}
	//////////////////////////////
			if(pagex==8)    
			{ 
				USART3_Send_Text("历史记录.b0.bco=");
				Tjc_data5(33808); 
				USART3_Send_Text("历史记录.b1.bco=");
				Tjc_data4(2016); 
				win_6_1_3=2;		
			}
		
			
		if(pagex==16)
		{          
				u16 i;		
				i=GetMeasurelen();              	                                  			
				if(i<350)                                   //小于7秒		 
				{	
					if((pef_bak<=400)&&(fvc_bak<400))
					{	
						USART3_Send_Text("page 曲线3");                  
						Tjc_End();      				
						
						if(Against1 > 0) {
							
							USART3_Send_Text("曲线3.t0.txt=\"吸 V-T\"");
							Tjc_End();  
							
						} else if(0 >= Against1) {
							
							USART3_Send_Text("曲线3.t0.txt=\"呼 V-T\"");
							Tjc_End(); 
							
						}
				
						Draw_line_FV(200,400,120,400);  
						Draw_line_VT(120,400,0.7); 	
					}   
					else if(((pef_bak>400)&&(pef_bak<=1000))&&(fvc_bak<=400))
					{	
						 USART3_Send_Text("page 曲线6");                  
						 Tjc_End();                                                        
						
						if(Against1 > 0) {
							
							USART3_Send_Text("曲线6.t0.txt=\"吸 V-T\"");
							Tjc_End();  
							
						} else if(0 >= Against1) {
							
							USART3_Send_Text("曲线6.t0.txt=\"呼 V-T\"");
							Tjc_End(); 
							
						}
				
						 Draw_line_FV(200,400,125,1000);                   
						 Draw_line_VT(120,400,1);  							 
					}
					else if(((pef_bak>1000)&&(pef_bak<=1500))&&(fvc_bak<=400))
					{	
						 USART3_Send_Text("page 曲线7");                  
						 Tjc_End();                                                        
						
							if(Against1 > 0) {
								
								USART3_Send_Text("曲线7.t0.txt=\"吸 V-T\"");
								Tjc_End();  
								
							} else if(0 >= Against1) {
								
								USART3_Send_Text("曲线7.t0.txt=\"呼 V-T\"");
								Tjc_End(); 
								
							}
							
						 Draw_line_FV(200,400,125,1500);                   
						 Draw_line_VT(120,400,1);  							 
					}
					else if(((pef_bak>400)&&(pef_bak<=1000))&&(fvc_bak<=600))
					{
						 USART3_Send_Text("page 曲线8");                  
						 Tjc_End();                                                        
						
							if(Against1 > 0) {
								
								USART3_Send_Text("曲线8.t0.txt=\"吸 V-T\"");
								Tjc_End();  
								
							} else if(0 >= Against1) {
								
								USART3_Send_Text("曲线8.t0.txt=\"呼 V-T\"");
								Tjc_End(); 
								
							}
							
						 Draw_line_FV(200,800,125,1000);                   
						 Draw_line_VT(120,800,0.7);  			   			
					}				
					else if((pef_bak<=500)&&((fvc_bak>400)&&(fvc_bak<=800)))
					{
						 USART3_Send_Text("page 曲线10");                  
						 Tjc_End(); 
						
							if(Against1 > 0) {
								
								USART3_Send_Text("曲线10.t0.txt=\"吸 V-T\"");
								Tjc_End();  
								
							} else if(0 >= Against1) {
								
								USART3_Send_Text("曲线10.t0.txt=\"呼 V-T\"");
								Tjc_End(); 
								
							}
							
						 Draw_line_FV(200,800,125,500);                   
						 Draw_line_VT(120,800,0.7);  						
					}		
					else if((pef_bak<=500)&&((fvc_bak>800)&&(fvc_bak<=1200)))      			
					{   
						 USART3_Send_Text("page 曲线11");                  
						 Tjc_End(); 
						
							if(Against1 > 0) {
								
								USART3_Send_Text("曲线11.t0.txt=\"吸 V-T\"");
								Tjc_End();  
								
							} else if(0 >= Against1) {
								
								USART3_Send_Text("曲线11.t0.txt=\"呼 V-T\"");
								Tjc_End(); 
								
							}
							
						 Draw_line_FV(204,1200,125,500);                    
						 Draw_line_VT(120,1200,0.56);  									
					}			
					else if(((pef_bak>400)&&(pef_bak<=600))&&((fvc_bak>400)&&(fvc_bak<=1200)))    
					{
						 USART3_Send_Text("page 曲线5");                  
						 Tjc_End(); 
						
							if(Against1 > 0) {
								
								USART3_Send_Text("曲线5.t0.txt=\"吸 V-T\"");
								Tjc_End();  
								
							} else if(0 >= Against1) {
								
								USART3_Send_Text("曲线5.t0.txt=\"呼 V-T\"");
								Tjc_End(); 
								
							}
							
						 Draw_line_FV(204,1200,120,1600);                  
						 Draw_line_VT(120,1200,0.7);  
					}
					else if((pef_bak<=400)&&(fvc_bak>1000)&&(fvc_bak<=1500))      			
					{   
						 USART3_Send_Text("page 曲线11");                  
						 Tjc_End(); 
						
							if(Against1 > 0) {
								
								USART3_Send_Text("曲线11.t0.txt=\"吸 V-T\"");
								Tjc_End();  
								
							} else if(0 >= Against1) {
								
								USART3_Send_Text("曲线11.t0.txt=\"呼 V-T\"");
								Tjc_End(); 
								
							}
							
						 Draw_line_FV(204,1200,125,500);                    
						 Draw_line_VT(120,1200,0.56);  											
					}
					else if(((pef_bak>600)&&(pef_bak<=1000))&&(fvc_bak<=600))    
					{
						 USART3_Send_Text("page 曲线8");                  
						 Tjc_End(); 
						
							if(Against1 > 0) {
								
								USART3_Send_Text("曲线8.t0.txt=\"吸 V-T\"");
								Tjc_End();  
								
							} else if(0 >= Against1) {
								
								USART3_Send_Text("曲线8.t0.txt=\"呼 V-T\"");
								Tjc_End(); 
								
							}
							
						 Draw_line_FV(200,800,125,1000);                   
						 Draw_line_VT(120,800,0.7);  
					}
					else
					{
						 USART3_Send_Text("page 曲线5");                  
						 Tjc_End(); 
						
							if(Against1 > 0) {
								
								USART3_Send_Text("曲线5.t0.txt=\"吸 V-T\"");
								Tjc_End();  
								
							} else if(0 >= Against1) {
								
								USART3_Send_Text("曲线5.t0.txt=\"呼 V-T\"");
								Tjc_End(); 
								
							}
							
						 Draw_line_FV(204,1200,120,1600);                  
						 Draw_line_VT(120,1200,0.7);  
					}	
				}
				else if(i>=350)             
				{
					 if(fvc_bak<=1200)
					 { 
						 USART3_Send_Text("page 曲线12");                  
						 Tjc_End(); 
						
							if(Against1 > 0) {
								
								USART3_Send_Text("曲线12.t0.txt=\"吸 V-T\"");
								Tjc_End();  
								
							} else if(0 >= Against1) {
								
								USART3_Send_Text("曲线12.t0.txt=\"呼 V-T\"");
								Tjc_End(); 
								
							}
							
						 Draw_line_FV(204,1200,125,500);                  
						 Draw_line_VT(120,1200,0.4);
					 }
					 else
					 {
							USART3_Send_Text("page 曲线13");                  
							Tjc_End(); 
						
							if(Against1 > 0) {
								
								USART3_Send_Text("曲线13.t0.txt=\"吸 V-T\"");
								Tjc_End();  
								
							} else if(0 >= Against1) {
								
								USART3_Send_Text("曲线13.t0.txt=\"呼 V-T\"");
								Tjc_End(); 
								
							}
							
							Draw_line_FV(240,1500,125,500);                  
							Draw_line_VT(125,1500,0.27);  	  
					 }
				}
			
				while(1)	               //上一页	
				{ 				
					if(KEY3==0)   
					{		                             
						while(!KEY3);         
						win_7_1_1=1;										
						USART3_Send_Text("click b0,1"); 
						Tjc_End();
						Serial_number(Serial_number_p);				
						fvc_Changeover();  					
						break;	 							            				
					}
				}

		}	
		
		
			
			

}	
#endif
#if defined LungDeviceTypeT
void KEY_up(void)                                                     
{	
  	if(pagex==1)                                 //第一页
		{				      	
			if(win_1==4)
			{		
				USART3_Send_Text("click b3,0");        		
				Tjc_End(); 			    
				USART3_Send_Text("click b2,1");        		
				Tjc_End(); 	
				win_1=3;          								
			}
			else if(win_1==3)
			{
				USART3_Send_Text("click b2,0");        		
				Tjc_End(); 			    
				USART3_Send_Text("click b1,1");        		
				Tjc_End(); 	
				win_1=2;          								
			}
			else if(win_1==2)
			{
				USART3_Send_Text("click b1,0");        		
				Tjc_End(); 			    
				USART3_Send_Text("click b0,1");        		
				Tjc_End(); 	
				win_1=1;          								
			}				
		}
	///////////////////////////////////////////////////////		
		if(pagex==2)                                //设置界面                                
		{				      	    
			if(win_1_1==5)
			{
				USART3_Send_Text("click b4,0"); 
				Tjc_End(); 
				USART3_Send_Text("click b3,1"); 
				Tjc_End(); 
				win_1_1=4;				
			}      
			else if(win_1_1==4)			
			{
				USART3_Send_Text("click b3,0"); 
				Tjc_End(); 
				USART3_Send_Text("click b2,1"); 
				Tjc_End(); 
				win_1_1=3;				
			}			
			else if(win_1_1==3)			
			{
				USART3_Send_Text("click b2,0"); 
				Tjc_End(); 
				USART3_Send_Text("click b1,1"); 
				Tjc_End();  
				win_1_1=2;				
			} 
			else if(win_1_1==2)			
			{
				USART3_Send_Text("click b1,0"); 
				Tjc_End(); 
				USART3_Send_Text("click b0,1"); 
				Tjc_End();  
				win_1_1=1;				
			} 

		}	
	//////////////////////////////////////////
    if(pagex==4)                                      //校准界面
    {						 
       if(win_4_1==5)
			 {				 
				 USART3_Send_Text("click b4,0"); 
    	   Tjc_End(); 
		     USART3_Send_Text("click b3,1"); 
    	   Tjc_End(); 
         win_4_1=4;			 
			 }
       else if(win_4_1==4)
			 {
				 USART3_Send_Text("click b3,0"); 
    	   Tjc_End(); 
		     USART3_Send_Text("click b2,1"); 
    	   Tjc_End(); 
         win_4_1=3;			        				 
       }
			 else if(win_4_1==3)
			 {
				 USART3_Send_Text("click b2,0"); 
    	   Tjc_End(); 
		     USART3_Send_Text("click b1,1"); 
    	   Tjc_End(); 
         win_4_1=2;			        				 
       }
			 else if(win_4_1==2)
			 {
				 USART3_Send_Text("click b1,0"); 
    	   Tjc_End(); 
		     USART3_Send_Text("click b0,1"); 
    	   Tjc_End(); 
         win_4_1=1;			        				 
       }			 
    }		
    //////////////////////////////////////		
    if(pagex==6) 
    {		   
			 if(win_6_1==4)
			 {
				 USART3_Send_Text("click b3,0");      
				 Tjc_End();						       
				 USART3_Send_Text("click b2,1");   
				 Tjc_End();
				 win_6_1=3;				
			 }
			 else if(win_6_1==3)
			 {
				 USART3_Send_Text("click b2,0");      
				 Tjc_End();						       
				 USART3_Send_Text("click b1,1");   
				 Tjc_End();
				 win_6_1=2;			 
			}
			 else if(win_6_1==4)
			 {
				USART3_Send_Text("click b1,0");      
				Tjc_End();						       
				USART3_Send_Text("click b0,1");   
				Tjc_End();
				win_6_1=3;			        				 
			}       			                 		 		    		
    }	
		if(pagex==7) 
    {	
      USART3_Send_Text("click b4,1"); 
      Tjc_End(); 
		  USART3_Send_Text("click b5,0");   
      Tjc_End(); 
		  win_7=1;
      return; 		 					
	  }
		if(pagex==8)    
    { 
		  USART3_Send_Text("历史记录.b1.bco=");
    	Tjc_data5(33808); 
	    USART3_Send_Text("历史记录.b0.bco=");
      Tjc_data4(2016); 
      win_6_1_3=1;		
    }

	if(pagex==16)
	{
		
			USART3_Send_Text("page 主菜单");            //退出 
			Tjc_End();
			USART3_Send_Text("click b0,1");       
			Tjc_End();
			Battery_pic();
			pagex=1;      
			win_1=1;

			Tjc_Serial_number(Serial_number_p);            //病历号    
			delay_ms(500);	
	}	

  if(pagex==19)
  {
    USART3_Send_Text("page 主菜单");             //退出 
		Tjc_End();
		delay_ms(50);
		USART3_Send_Text("click b1,1");             //呼吸监测退出	  
  	Tjc_End();
                             	
		Battery_pic();
		Whoo_hoo=3;		    		
    pagex=1;
		win_1=2;

		Tjc_Serial_number(Serial_number_p);             //病历号    	
    TIM_Cmd(TIM4,DISABLE);
    TIM_Cmd(TIM3,DISABLE);	 		
		TIM_Cmd(TIM2,DISABLE);	
		EXTI->IMR&=~(EXTI_Line6); 
		delay_ms(500);
		return;  	
  }
	
	if(pagex==21)
	{
		USART3_Send_Text("page 主菜单");             //退出 
		Tjc_End();
		delay_ms(50);
		USART3_Send_Text("click b2,1");             
		Tjc_End();
		                         	
		Battery_pic();
		Whoo_hoo=3;		    		
		pagex=1;
		win_1=3;
		
		Tjc_Serial_number(Serial_number_p);             //病历号    	
		TIM_Cmd(TIM4,DISABLE);
		TIM_Cmd(TIM3,DISABLE);	 		
		TIM_Cmd(TIM2,DISABLE);	
		EXTI->IMR&=~(EXTI_Line6); 
		delay_ms(500);
		return;  	
	}	
	 
 }		
///////////////////////////////////////////////////////////	
void KEY_Down(void)
{
		if(pagex==1)                                   //第一页
		{				      	
			if(win_1==1)                                 
			{
					USART3_Send_Text("click b0,0");        		
					Tjc_End(); 			    
					USART3_Send_Text("click b1,1");        		
					Tjc_End(); 	
					win_1=2;
			}
			else if(win_1==2)
			{
					USART3_Send_Text("click b1,0");        		
					Tjc_End(); 			    
					USART3_Send_Text("click b2,1");        		
					Tjc_End(); 	
					win_1=3;       				
			}
			else if(win_1==3)      
			{
					USART3_Send_Text("click b2,0");        		
					Tjc_End(); 			    
					USART3_Send_Text("click b3,1");        		
					Tjc_End(); 	
					win_1=4;       				  				
			}
		}		
//////////////////////////////////////         
			if(pagex==2)                                       
			{ 				
				if(win_1_1==0)
				{		  
					USART3_Send_Text("click b5,0"); 
					Tjc_End(); 
					USART3_Send_Text("click b0,1"); 
					Tjc_End(); 
					win_1_1=1;				
				}
				else if(win_1_1==1)
				{		  
					USART3_Send_Text("click b0,0"); 
					Tjc_End(); 
					USART3_Send_Text("click b1,1"); 
					Tjc_End(); 
					win_1_1=2;				
				}
				else if(win_1_1==2)
				{
					USART3_Send_Text("click b1,0"); 
					Tjc_End(); 
					USART3_Send_Text("click b2,1"); 
					Tjc_End(); 
					win_1_1=3;				
				}	
				else if(win_1_1==3)			
				{
					USART3_Send_Text("click b2,0"); 
					Tjc_End(); 
					USART3_Send_Text("click b3,1"); 
					Tjc_End(); 
					win_1_1=4;				
				}   
				else if(win_1_1==4)			
				{
					USART3_Send_Text("click b3,0"); 
					Tjc_End(); 
					USART3_Send_Text("click b4,1"); 
					Tjc_End(); 
					win_1_1=5;				
				}   
				
			}
			if(pagex==4)                                 //定标选择
			{
				if(win_4_1==1)        
				{         
					USART3_Send_Text("click b0,0"); 
					Tjc_End(); 
					USART3_Send_Text("click b1,1"); 
					Tjc_End(); 
					win_4_1=2; 
					return;  				
				}
				else if(win_4_1==2)
				{
					USART3_Send_Text("click b1,0"); 
					Tjc_End(); 
					USART3_Send_Text("click b2,1"); 
					Tjc_End(); 
					win_4_1=3;			
					return;  				
				} 
				else if(win_4_1==3)
				{
					USART3_Send_Text("click b2,0"); 
					Tjc_End(); 
					USART3_Send_Text("click b3,1"); 
					Tjc_End(); 
					win_4_1=4;			
					return;  				
				} 
				else if(win_4_1==4)
				{
					USART3_Send_Text("click b3,0"); 
					Tjc_End(); 
					USART3_Send_Text("click b4,1"); 
					Tjc_End(); 
					win_4_1=5;			
					return;  				
				} 
			}
	    //////////////////////////////////////////
			if(pagex==6)  
			{
				if(win_6_1==1) 
				{    
					USART3_Send_Text("click b0,0");      
					Tjc_End();						       
					USART3_Send_Text("click b1,1");   
					Tjc_End();
					win_6_1=2;				
				}
				else if(win_6_1==2)
				{
					USART3_Send_Text("click b1,0");      
					Tjc_End();						       
					USART3_Send_Text("click b2,1");   
					Tjc_End();
					win_6_1=3;				
				}
				else if(win_6_1==3)			
				{
					USART3_Send_Text("click b2,0");      
					Tjc_End();						       
					USART3_Send_Text("click b3,1");   
					Tjc_End();
					win_6_1=4;				    				      			    		
				}
			}
			//////////////////////////////
			if(pagex==7)  
			{
				USART3_Send_Text("click b4,0"); 
				Tjc_End(); 
				USART3_Send_Text("click b5,1"); 
				Tjc_End(); 
				win_7=2;
				return; 
		//  win_7=3;		
			}
	//////////////////////////////
			if(pagex==8)    
			{ 
				USART3_Send_Text("历史记录.b0.bco=");
				Tjc_data5(33808); 
				USART3_Send_Text("历史记录.b1.bco=");
				Tjc_data4(2016); 
				win_6_1_3=2;		
			}
		
			
		if(pagex==16)
		{          
				u16 i;		
				i=GetMeasurelen();              	                                  			
				if(i<350)                                   //小于7秒		 
				{	
					if((pef_bak<=400)&&(fvc_bak<400))
					{	
						USART3_Send_Text("page 曲线3");                  
						Tjc_End();      				
						
						if(Against1 > 0) {							
							USART3_Send_Text("曲线3.t0.txt=\"吸 V-T\"");						
						} else if(0 >= Against1) {							
							USART3_Send_Text("曲线3.t0.txt=\"呼 V-T\"");
						}
							Tjc_End(); 	
				
						Draw_line_FV(200,400,120,400);  
						Draw_line_VT(120,400,0.7); 	
					}   
					else if(((pef_bak>400)&&(pef_bak<=1000))&&(fvc_bak<=400))
					{	
						 USART3_Send_Text("page 曲线6");                  
						 Tjc_End();                                                        
						
						if(Against1 > 0) {							
							USART3_Send_Text("曲线6.t0.txt=\"吸 V-T\"");							
						} else if(0 >= Against1) {							
							USART3_Send_Text("曲线6.t0.txt=\"呼 V-T\"");
						}
							Tjc_End(); 	
				
						 Draw_line_FV(200,400,125,1000);                   
						 Draw_line_VT(120,400,1);  							 
					}
					else if(((pef_bak>1000)&&(pef_bak<=1500))&&(fvc_bak<=400))
					{	
						 USART3_Send_Text("page 曲线7");                  
						 Tjc_End();                                                        
						
							if(Against1 > 0) {								
								USART3_Send_Text("曲线7.t0.txt=\"吸 V-T\"");								
							} else if(0 >= Against1) {								
								USART3_Send_Text("曲线7.t0.txt=\"呼 V-T\"");
							}
							  Tjc_End(); 		
							
						 Draw_line_FV(200,400,125,1500);                   
						 Draw_line_VT(120,400,1);  							 
					}
					else if(((pef_bak>400)&&(pef_bak<=1000))&&(fvc_bak<=600))
					{
						 USART3_Send_Text("page 曲线8");                  
						 Tjc_End();                                                        
						
							if(Against1 > 0) {								
								USART3_Send_Text("曲线8.t0.txt=\"吸 V-T\"");														
							} else if(0 >= Against1) {								
								USART3_Send_Text("曲线8.t0.txt=\"呼 V-T\"");							
							}
								Tjc_End(); 	
							
						 Draw_line_FV(200,800,125,1000);                   
						 Draw_line_VT(120,800,0.7);  			   			
					}				
					else if((pef_bak<=500)&&((fvc_bak>400)&&(fvc_bak<=800)))
					{
						 USART3_Send_Text("page 曲线10");                  
						 Tjc_End(); 
						
							if(Against1 > 0) {								
								USART3_Send_Text("曲线10.t0.txt=\"吸 V-T\"");								
							} else if(0 >= Against1) {								
								USART3_Send_Text("曲线10.t0.txt=\"呼 V-T\"");
							}
							  Tjc_End();		
							
						 Draw_line_FV(200,800,125,500);                   
						 Draw_line_VT(120,800,0.7);  						
					}		
					else if((pef_bak<=500)&&((fvc_bak>800)&&(fvc_bak<=1200)))      			
					{   
						 USART3_Send_Text("page 曲线11");                  
						 Tjc_End(); 
						
							if(Against1 > 0) {								
								USART3_Send_Text("曲线11.t0.txt=\"吸 V-T\""); 								
							} else if(0 >= Against1) {								
								USART3_Send_Text("曲线11.t0.txt=\"呼 V-T\"");
							}
							Tjc_End(); 		
							
						 Draw_line_FV(204,1200,125,500);                    
						 Draw_line_VT(120,1200,0.56);  									
					}			
					else if(((pef_bak>400)&&(pef_bak<=600))&&((fvc_bak>400)&&(fvc_bak<=1200)))    
					{
						 USART3_Send_Text("page 曲线5");                  
						 Tjc_End(); 
						
							if(Against1 > 0) {								
								USART3_Send_Text("曲线5.t0.txt=\"吸 V-T\"");							
							} else if(0 >= Against1) {								
								USART3_Send_Text("曲线5.t0.txt=\"呼 V-T\"");	
							}
							Tjc_End(); 
							
						 Draw_line_FV(204,1200,120,1600);                  
						 Draw_line_VT(120,1200,0.7);  
					}
					else if((pef_bak<=400)&&(fvc_bak>1000)&&(fvc_bak<=1500))      			
					{   
						 USART3_Send_Text("page 曲线11");                  
						 Tjc_End(); 
						
							if(Against1 > 0) {								
								USART3_Send_Text("曲线11.t0.txt=\"吸 V-T\""); 								
							} else if(0 >= Against1) {								
								USART3_Send_Text("曲线11.t0.txt=\"呼 V-T\"");					
							}
							Tjc_End(); 		
							
						 Draw_line_FV(204,1200,125,500);                    
						 Draw_line_VT(120,1200,0.56);  											
					}
					else if(((pef_bak>600)&&(pef_bak<=1000))&&(fvc_bak<=600))    
					{
						 USART3_Send_Text("page 曲线8");                  
						 Tjc_End(); 
						
							if(Against1 > 0) {								
								USART3_Send_Text("曲线8.t0.txt=\"吸 V-T\"");																
							} else if(0 >= Against1) {								
								USART3_Send_Text("曲线8.t0.txt=\"呼 V-T\"");																
							}
							Tjc_End(); 
							
						 Draw_line_FV(200,800,125,1000);                   
						 Draw_line_VT(120,800,0.7);  
					}
					else
					{
						 USART3_Send_Text("page 曲线5");                  
						 Tjc_End(); 
						
							if(Against1 > 0) {								
								USART3_Send_Text("曲线5.t0.txt=\"吸 V-T\"");								 								
							} else if(0 >= Against1) {								
								USART3_Send_Text("曲线5.t0.txt=\"呼 V-T\"");														
							}
							Tjc_End(); 		
							
						 Draw_line_FV(204,1200,120,1600);                  
						 Draw_line_VT(120,1200,0.7);  
					}	
				}
				else if(i>=350)             
				{
					 if(fvc_bak<=1200)
					 { 
						 USART3_Send_Text("page 曲线12");                  
						 Tjc_End(); 
						
							if(Against1 > 0) {								
								USART3_Send_Text("曲线12.t0.txt=\"吸 V-T\"");			
							} else if(0 >= Against1) {								
								USART3_Send_Text("曲线12.t0.txt=\"呼 V-T\"");						
							}
							Tjc_End(); 		
							
						 Draw_line_FV(204,1200,125,500);                  
						 Draw_line_VT(120,1200,0.4);
					 }
					 else
					 {
							USART3_Send_Text("page 曲线13");                  
							Tjc_End(); 
						
							if(Against1 > 0) {								
								USART3_Send_Text("曲线13.t0.txt=\"吸 V-T\"");							
							} else if(0 >= Against1) {								
								USART3_Send_Text("曲线13.t0.txt=\"呼 V-T\"");
							}
							Tjc_End(); 	
							
							Draw_line_FV(240,1500,125,500);                  
							Draw_line_VT(125,1500,0.27);  	  
					 }
				}
	//      else if(i>500)
	//      {	
	//				 Draw_line_FV13();                  
	//				 Draw_line_VT13();  	 
	//      }				
				while(1)	               //上一页	
				{ 				
					if(KEY3==0)   
					{		                             
						while(!KEY3);         
						win_7_1_1=1;										
						USART3_Send_Text("click b0,1"); 
						Tjc_End();
						Tjc_Serial_number(Serial_number_p);				
						fvc_Changeover();  					
						break;	 							            				
					}
				}
		}	
}			
#endif

 


////////////////OK键/////////////////////
void KEY_ok(void)
{ 
	u16 i;
	u32 CalibCoeff=0;		
  if(pagex==1)                                       //第一页
	{ 
		if(win_1==1)
		{            			
			USART3_Send_Text("page 测试中");               //肺功能
			Tjc_End();
			s_bMeasureFinished = false;
			s_bUserStartMeasure = false;
			
      Battery_pic();                                 //变换介面时,显示电池图标       			
			Tjc_Serial_number(Serial_number_p);			
			//Switching1=0;                                  //RS2105?NC-COM??
			//Switching2=0; 	                               //RS2105?NC-COM??				       			
			SwitchOpt(0);
			
			Q4_CON=0;	                                     //打开涡轮风扇			
			Q4ConWacth(1,0);	
			
			EXTI->IMR|=EXTI_Line6;
      TIM_Cmd(TIM3,ENABLE);								
			Whoo_hoo=0;			
			ceshi_on=1;
      Done=0;		
			delay_ms(100);
			giu=0;
			Against1 = 0;
			while(!Done)		
			{				
	      if(MeasureFinished())                        //判断是否测量结束      
				{
					fvc_Changeover();
					OffMeasure();    
					TIM_Cmd(TIM1,ENABLE);  
					Done=1;  
        }         				
      	if(!KEY3)                                    //退出测试                     
				{
					while(!KEY3);			
					pagex=1;
					win_1=1;       	
					USART3_Send_Text("page 主菜单");
					Tjc_End();
					
					Battery_pic();                             //变换介面时,显示电池图标 
          Tjc_Serial_number(Serial_number_p);							
					USART3_Send_Text("click b0,1");                                   		
					Tjc_End(); 					
	  
					ceshi_on=0;					
          Done=1;
          OffMeasure();         					
										
			    giu=0;
					delay_ms(500);	
					return;  					
				}				
			}	
	
			pagex=16;
			win_7_1_1=1; 
			delay_ms(500);	
			return; 
    }				
		else if(win_1==2)                                 //呼吸监测 
		{ 
			USART3_Send_Text("page 呼吸监测");
			Tjc_End();
			Tjc_Serial_number(Serial_number_p);			
      Battery_pic();                                //变换介面时,显示电池图标       		
			//Switching1=1;                                  //RS2105?NC-COM??
			//Switching2=1; 	                               //RS2105?NC-COM?? 		
			SwitchOpt(1);
			
			Whoo_hoo=1;                                    //呼吸标志位置1	                          
			monitor_page=0; 		
						
      Q4_CON=0;	 			                               //打开涡轮风扇
			Q4ConWacth(2,0);	
		
			pagex=19;
      TIM_Cmd(TIM2,ENABLE);		
      TIM_Cmd(TIM4,ENABLE); 		
      EXTI->IMR|=EXTI_Line6; 				
			return;   	  			
		}    		   					
		else if(win_1==3)                                 //历史记录   
		{               

			USART3_Send_Text("page 训练档位选择");                 
			Tjc_End();						
			
			if(train_level > 10){				
				train_level = 5;				
			}
			
			Tjc_ShowFamat_str_xx("n35.val=",train_level);			
			
			while(1)
			{  				
				if(KEY3==0)   
				{	          
					delay_ms(100);
			 g3:if(KEY3==0)
					{											   					 
						 train_level++;
						 
						 if(train_level > 10){								
								train_level = 10;								
							}
						 						
						Tjc_ShowFamat_str_xx("n35.val=",train_level);	
							
						 delay_ms(500);
						 goto g3;						 

					}
				} 
				else if(KEY2==0)
				{				
					delay_ms(100);
			 g4:if(KEY2==0)
					{											   									 
						train_level--;
						
						if(train_level < 1){							
							train_level = 1;							
						}
					
						Tjc_ShowFamat_str_xx("n35.val=",train_level);
						delay_ms(500);
						goto g4;
						
					}						
				}     
				else if(KEY4==0)
				{						                                         	 
						while(!KEY4);
						Automatic_shutdown=0; 	
						USART3_Send_Text("get n35.val");                      //从屏获取训练档位
						Tjc_End();
						delay_ms(10);	
						train_level=Screen_data[1]; 	                      //屏获的训练档位 									                                          

						W25QXX_Read(readAge,Serial_number_p*45-45,2);
										
						USART3_Send_Text("page 呼吸训练");
						Tjc_End();		
						//Switching1=1;                                  //RS2105?NC-COM??
						//Switching2=1; 	                               //RS2105?NC-COM?? 		
						SwitchOpt(1);
					
					  Whoo_hoo=2;                                    //呼吸标志位置1	                          			
						
						Q4_CON=0;	 			                               //打开涡轮风扇
						Q4ConWacth(3,0);	
				
					  pagex=21;
						period_now = -1.0;
						MEP = 0;
						MIP = 0;
						relative_MEP = 0;
						relative_MIP = 0;
						score_MEP = 0;
						score_MIP = 0;
						current_test_max_MEP = 0;
						current_test_max_MIP = 0;
						test_MEP_control = 0;
						test_MIP_control = 0;
						max_MEP = 0;
						max_MIP = 0;						
					
						Tjc_ShowFamat_str_0_xx("呼吸训练.n0.val=",score_MEP);						 
						Tjc_ShowFamat_str_0_xx("呼吸训练.n1.val=",score_MIP);											
						Tjc_ShowFamat_str_0_xx("呼吸训练.n28.val=",MEP);				
						Tjc_ShowFamat_str_0_xx("呼吸训练.n30.val=",current_test_max_MEP);						
						Tjc_ShowFamat_str_0_xx("呼吸训练.n32.val=",max_MEP);																	
						Tjc_ShowFamat_str_0_xx("呼吸训练.n29.val=",MIP);
						Tjc_ShowFamat_str_0_xx("呼吸训练.n31.val=",current_test_max_MIP);								
						Tjc_ShowFamat_str_0_xx("呼吸训练.n33.val=",max_MIP);				
						
						TIM_Cmd(TIM2,ENABLE);		
						TIM_Cmd(TIM3,ENABLE);
						TIM_Cmd(TIM4,ENABLE); 		
						EXTI->IMR|=EXTI_Line6;
					 
					  delay_ms(500);

					 return; 
				} 					

			}       			
		}
		else if(win_1==4)                                //设置
		{ 
			USART3_Send_Text("page 设置1");
			Tjc_End();
			pagex=2;
	                              
			win_1_1=1;   
			USART3_Send_Text("click b0,1");                                   		
			Tjc_End();
			delay_ms(500);	         			
			return;   			
		}
  }		
	////////////////////////////////////////////
	if(pagex==2)                                        
  {
		if(win_1_1==0)                                 //历史记录   
		{ 			
			if(Serial_number_p==1)
			  i=Serial_number_p;
      else			
			  i=Serial_number_p-1;                         			
			USART3_Send_Text("page 病历号");                 
			Tjc_End();						
			
			Tjc_ShowFamat_str_xx("n0.val=",i);		
			
			win_6_1=1;
			pagex=6;
			while(1)
			{  				
				if(KEY3==0)   
				{	          
					delay_ms(100);
			 g1:if(KEY3==0)
					{											   					 
					 if(i<Serial_number_p-1)              
					 {
						 i++;					 
						 Tjc_ShowFamat_str_xx("n0.val=",i);								 
						 delay_ms(500);
						 goto g1;						 
					 }
					}
				} 
				else if(KEY2==0)
				{				
					delay_ms(100);
			 g2:if(KEY2==0)
					{											   									 
						if(i>1)
						{ 
							i--;
							Tjc_ShowFamat_str_xx("n0.val=",i);		
							delay_ms(500);
							goto g2;
						}								
					}						
				}     
				else if(KEY4==0)
				{
					 u8 n=0;                                              	 
					 while(!KEY4);
           Automatic_shutdown=0; 	
           USART3_Send_Text("click b0,1");   
			     Tjc_End(); 					
           USART3_Send_Text("get n0.val");                      //从屏获取历史记录的病历号 
			     Tjc_End();
					 delay_ms(10);	
           Record_number=Screen_data[1]; 	                      //屏获的历史记录病历号 									                                          
					 while(1)
					 {
						 if(KEY2==0)
				     {				
					     while(!KEY2);
               Automatic_shutdown=0;  								         
							 USART3_Send_Text("click b0,0");   
							 Tjc_End();						             							
							 USART3_Send_Text("click b1,1");   
							 Tjc_End();
							 n++;								                
             } 					
						 else if(KEY3==0)
						 {
							 while(!KEY3);
               Automatic_shutdown=0;  								
							 USART3_Send_Text("click b0,1");   
							 Tjc_End();						             							
							 USART3_Send_Text("click b1,0");   
							 Tjc_End();
							 n=0;								 						 		 						 
						 }
						 if(KEY4==0)
						 {
							 while(!KEY4);
               Automatic_shutdown=0;  							
							 if(n==0)                                //确定退出               
							 {
									USART3_Send_Text("page 寻问删除"); 									
									Tjc_End();
									USART3_Send_Text("click b0,1");   
									Tjc_End();													 
									pagex=6;
									win_6_1=1;
									break;
							 } 
							 else if(n==1)                           //放弃退出
							 {
									Automatic_shutdown=0;
									USART3_Send_Text("page 设置1"); 									
									Tjc_End(); 
  								 
								 	win_1_1=1;
									pagex=2;
									USART3_Send_Text("click b0,1");   
									Tjc_End();									 
									Tjc_Serial_number(Serial_number_p);      //病历号							 
			
									break;                 	 								 
               }					 
             }
           }						 					
					 delay_ms(500);
           break;	 					 
					 //return; 
				} 					
			}       			
		}
    else if(win_1_1==1)                                     //进入个人数设置界面
    {			
			u8 redadds[6];
			USART3_Send_Text("page 个人信息");   
      Tjc_End();    	
      USART3_Send_Text("n0.val=");                     //病历号
    	USART3_Send_Byte(Serial_number_p/10+0X30);
			USART3_Send_Byte(Serial_number_p%10+0X30);						
			Tjc_End();			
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
				
			USART3_Send_Text("click b0,1");       
			Tjc_End();
			
      pagex=14;			
      delay_ms(500);  
      //return; 			
    }
    else if(win_1_1==2)                                //进入校准设置界面     
    {
			 USART3_Send_Text("page 校准选择");
			 Tjc_End();	
			 USART3_Send_Text("click b0,1");   
       Tjc_End();	      
			 pagex=4;
			 win_4_1=1;
			 delay_ms(500);			
       return; 						
    }
    else if(win_1_1==3)                              //进入时间设置界面 
    {  			
			 USART3_Send_Text("page 时间设置");
			 Tjc_End();      		
      
       USART3_Send_Text("t0.bco=");
       Tjc_data5(64536);							
			 pagex=3;
			 delay_ms(500);      		
		}			
    else if(win_1_1==4)                               //进入关于        
    {
			USART3_Send_Text("page 版本号");
			Tjc_End();	
    	pagex=20;		
			USART2_Send_Byte(0x12);
      delay_ms(500);
      return; 				
    }
    else if(win_1_1==5)                               //从参数界面退出   
    {
			USART3_Send_Text("page 主菜单");
			Tjc_End();	
		  USART3_Send_Text("click b3,1");   
      Tjc_End();
       
      Battery_pic();                                 //变换介面时,显示电池图标 	   			
			win_1=4;			
      pagex=1;
					
			Tjc_Serial_number(Serial_number_p);                 //病历号      			
      delay_ms(500);
      return; 						
		}	
  }	
  //////////////////////////////////////////////	
  if(pagex==3)                                        //时间设置界面
  {	
		u8 n=1;
    while(1)			
	 	{
			if(KEY2==0)                                     //下                              	
		  {
		  	while(!KEY2);
        Automatic_shutdown=0;  
        if(n==1)
        {           					
					USART3_Send_Text("t0.bco=");                //年  
          Tjc_data5(1342);			                      	
	        USART3_Send_Text("t1.bco=");       
				  Tjc_data5(64536);		
          n++;					
        }
        else if(n==2)
        {
					USART3_Send_Text("t1.bco=");                 
          Tjc_data5(1342);		
          USART3_Send_Text("t2.bco=");
          Tjc_data5(64536);		
          n++;										
        }
        else if(n==3)
        {
          USART3_Send_Text("t2.bco=");
          Tjc_data5(1342);			
	        USART3_Send_Text("t3.bco=");
          Tjc_data5(64536);
          n++;										
        }        
				else if(n==4)
        {
          USART3_Send_Text("t3.bco=");
          Tjc_data5(1342);			
	        USART3_Send_Text("t4.bco=");
          Tjc_data5(64536);
          n++;										
        }
				else if(n==5)
        {
					USART3_Send_Text("t4.bco=");
          Tjc_data5(1342);		
					USART3_Send_Text("click b0,1");	
          Tjc_End();        		
          n++;										
        }
      }			
			if(KEY3==0)                                    //上                              	
		  {
		  	while(!KEY3);
        Automatic_shutdown=0;  
			  if(n==6)
				{         
	        USART3_Send_Text("t4.bco=");
          Tjc_data5(64536);
					USART3_Send_Text("click b0,0");	
          Tjc_End();
          n--;																		
        }
				else if(n==5)
				{
         	USART3_Send_Text("t4.bco=");
          Tjc_data5(1342);
	        USART3_Send_Text("t3.bco=");
          Tjc_data5(64536);
          n--;																		
        }
				else if(n==4)
				{
         	USART3_Send_Text("t3.bco=");
          Tjc_data5(1342);		
          USART3_Send_Text("t2.bco=");
          Tjc_data5(64536);		
          n--;																		
        }
        else if(n==3)
				{
         	USART3_Send_Text("t2.bco=");  
          Tjc_data5(1342);				
	        USART3_Send_Text("t1.bco=");       
				  Tjc_data5(64536);		
          n--;																		
        } 
        else if(n==2)
				{
         	USART3_Send_Text("t1.bco=");  
          Tjc_data5(1342);				
	        USART3_Send_Text("t0.bco=");       
				  Tjc_data5(64536);		
          n--;																		
        }				
			}
      if(KEY4==0)                                    //OK                             	
		  {				
		  	while(!KEY4);
        Automatic_shutdown=0;				
        if(n==1)                                     //调整年
        {
					USART3_Send_Text("t0.bco=");
					Tjc_data5(64512);           	         					      					
          i=Screen_data[1]*256+Screen_data[0];
					while(1)              
 	        { 						
						if(KEY3==0)    
						{
							delay_ms(200); 
              Automatic_shutdown=0;
              i++;
              USART3_Send_Text("n0.val=");
							Tjc_data4(i);               	
            }
            else if(KEY2==0)                                     
						{                                               
							delay_ms(200); 
              Automatic_shutdown=0;                            
              i--;
              USART3_Send_Text("n0.val=");
							Tjc_data4(i);              					
            } 
            else if(KEY4==0)    
						{						
							while(!KEY4);
              Automatic_shutdown=0;
							USART3_Send_Text("t0.bco=");
					   	Tjc_data5(64536); 
              USART3_Send_Text("rtc0=");                 
							Tjc_data4(i);							
              delay_ms(500);		 							
						  break;																
            }				
          }					
				}
				else if(n==2)                             //调整月     
				{
				  USART3_Send_Text("t1.bco=");
					Tjc_data5(64512);           	         					    
					i=Screen_data[2];
          while(1)              
 	        { 						
						if(KEY3==0)    
						{
							delay_ms(200); 
              Automatic_shutdown=0;              
							i++;
							if(i>12)
								i=12; 
              USART3_Send_Text("n1.val=");
							Tjc_data4(i);               	
            }
            if(KEY2==0)                                     
						{                                               
							delay_ms(200);                                
              Automatic_shutdown=0;
              if(i!=0)							
                i--;							
              USART3_Send_Text("n1.val=");
							Tjc_data4(i);              					
            } 
            if(KEY4==0)    
						{
							while(!KEY4);
              Automatic_shutdown=0;
							USART3_Send_Text("t1.bco=");
					    Tjc_data5(64536);
              USART3_Send_Text("rtc1=");                  		
                Tjc_data4(i);							
						  break;
            }						
          }											
        }	
        else if(n==3)                                 //调整日 
				{
				  USART3_Send_Text("t2.bco=");
					Tjc_data5(64512);           	         					 
					i=Screen_data[3];
          while(1)              
 	        { 						
						if(KEY3==0)    
						{
							delay_ms(200); 
              Automatic_shutdown=0;              
							i++;
							if(i>31)
								i=31; 
              USART3_Send_Text("n2.val=");
							Tjc_data4(i);               	
            }
            if(KEY2==0)                                     
						{                                               
							delay_ms(200);                                 
              Automatic_shutdown=0;
              if(i!=0)							
                i--;							
              USART3_Send_Text("n2.val=");
							Tjc_data4(i);              					
            } 
            if(KEY4==0)    
						{
							while(!KEY4);
              Automatic_shutdown=0;
							USART3_Send_Text("t2.bco=");
					   	Tjc_data5(64536);
              USART3_Send_Text("rtc2=");                
              Tjc_data4(i);							
						  break;
            }						
          }											
        }	
        else if(n==4)                             //调整时     
				{
				  USART3_Send_Text("t3.bco=");
					Tjc_data5(64512);           	         					
					i=Screen_data[4];
          while(1)              
 	        { 						
						if(KEY3==0)    
						{
							delay_ms(200); 
              Automatic_shutdown=0;              
							i++;
							if(i>24)
								i=24; 
              USART3_Send_Text("n3.val=");
							Tjc_data4(i);               	
            }
            if(KEY2==0)                                     
						{                                               
							delay_ms(200);                                  
              Automatic_shutdown=0;
              if(i!=0)							
                i--;							
              USART3_Send_Text("n3.val=");
							Tjc_data4(i);              					
            } 
            if(KEY4==0)    
						{
							while(!KEY4);
              Automatic_shutdown=0;
							USART3_Send_Text("t3.bco=");
					    Tjc_data5(64536);
              USART3_Send_Text("rtc3=");                  
              Tjc_data4(i);							
						  break;
            }						
          }											
        }	
        else if(n==5)                                 //调整分
				{
				  USART3_Send_Text("t4.bco=");
					Tjc_data5(64512);           	         					   
					i=Screen_data[5];
          while(1)              
 	        { 						
						if(KEY3==0)    
						{
							delay_ms(200); 
              Automatic_shutdown=0;              
							i++;
							if(i>60)
								i=60; 
              USART3_Send_Text("n4.val=");
							Tjc_data4(i);               	
            }
            if(KEY2==0)                                     
						{                                               
							delay_ms(200);                                  
              Automatic_shutdown=0;
              if(i!=0)							
                i--;							
              USART3_Send_Text("n4.val=");
							Tjc_data4(i);              					
            } 
            if(KEY4==0)    
						{
							while(!KEY4);
              Automatic_shutdown=0;
							USART3_Send_Text("t4.bco=");
					    Tjc_data5(64536);
              USART3_Send_Text("rtc4=");                  
              Tjc_data4(i);							
						  break;
            }						
          }											
        }				
        if(n==6)
			  {                	
          USART3_Send_Text("page 设置1");
			    Tjc_End();
					USART3_RX_STA=0;					
          USART3_Send_Text("click b2,1");	
          Tjc_End();
          USART3_RX_STA=0;						
					pagex=2;
          win_1_1=3;
          delay_ms(500);   					
					break;						 					
        }      				
      }				
		}	
       	
  }	
  //////////////////////校准//////////////////////////	
  if(pagex==4)                                 
  {	
		if(win_4_1==1)
		{ 									  
			USART3_Send_Text("page 校准");
			Tjc_End();
			USART3_Send_Text("校准.t0.txt=\"2L校准中\"");
			Tjc_End();
			//Switching1=0;                                 
			//Switching2=0; 
			SwitchOpt(0);
			Q4_CON=0;	                                     //打开涡轮风扇			      								
			Q4ConWacth(4,0);	
			
			TIM_Cmd(TIM2,ENABLE);		
			TIM_Cmd(TIM3,ENABLE);
			TIM_ITConfig(TIM3,TIM_IT_CC1,ENABLE);  	
			EXTI->IMR|=EXTI_Line6; 	   
      giu=0;				
      Q4_CON=0; 
      Q4ConWacth(5,0);				

      for(i=0;i<3;)
			{	
        USART3_Send_Text("n0.val=");
				USART3_Send_Byte((i+1)+0X30); 	
			  Tjc_End();			
 				if(KEY4==0)    
				{
					while(!KEY4);                                                                    
          OffMeasure(); 	                                    
				  EXTI->IMR&=~(EXTI_Line6);           
					goto P3;			                     		     //退出校准
 				}					              			
        while(MeasureFinished())                     //判断是否测量结束            
        { 
          OffMeasure(); 					
					EXTI->IMR|=EXTI_Line6; 					
					CalibCoeff+=(GetrespWave()/100.0f);                        					
          SOUNDS=1;	                                    
	        delay_ms(100);
	        SOUNDS=0;				     
          if(i<2)									  					    										 
					{	EXTI->IMR|=EXTI_Line6;giu=0;}      
				  i++;
          break;					
        }				
      }    		
			OffMeasure();                                //关闭测量		
			CalibCoeff=CalibCoeff/3;
			if((CalibCoeff<600)||(CalibCoeff>800))         //校准值不在600-800，不要 
			{
         USART3_Send_Text("page 校准值无效");	
		     Tjc_End();       			    
				 delay_ms(1000);  
				 delay_ms(1000);
      }
      else
      {
				 uint8_t WriteCoeff[2];
							
				 WriteCoeff[0]=CalibCoeff/10;          //写2L校准值  
				 WriteCoeff[1]=CalibCoeff%10;
				 W25QXX_Write(WriteCoeff,2097141,2); 					
      }				
		
			USART3_Send_Text("page 主菜单");	
		  Tjc_End(); 
      USART3_Send_Text("click b0,1");
		  Tjc_End(); 
			
			Battery_pic();                          //变换介面时,显示电池图标 			
			Tjc_Serial_number(Serial_number_p);
		
      pagex=1;
			win_1=1;	     					
    }
    else if(win_4_1==2)
		{ 				
		  USART3_Send_Text("page 校准");
			Tjc_End();
			USART3_Send_Text("校准.t0.txt=\"3.0L校准中\"");
			Tjc_End();
      //////////////////
      //Switching1=0;                                  //RS2105?NC-COM
			//Switching2=0; 	                               //RS2105?NC-COM    	
	     SwitchOpt(0);
			
			Q4_CON=0;	                                     //打开涡轮风扇			      								
			Q4ConWacth(6,0);	
			
			TIM_Cmd(TIM2,ENABLE);		
			TIM_Cmd(TIM3,ENABLE);
		  TIM_ITConfig(TIM3,TIM_IT_CC1,ENABLE);  	
			EXTI->IMR|=EXTI_Line6; 	   
      giu=0;    		
			for(i=0;i<3;)
			{	
        USART3_Send_Text("n0.val=");
				USART3_Send_Byte((i+1)+0X30); 	
			  Tjc_End();
			  if(KEY4==0)    
				{
					while(!KEY4);                                                                    
          OffMeasure(); 	                                    
				  EXTI->IMR&=~(EXTI_Line6);           
					goto P3;			                     		     //退出校准
 				}			              			
        while(MeasureFinished())                     //判断是否测量结束            
        { 
          OffMeasure(); 					
					EXTI->IMR|=EXTI_Line6; 	 
					CalibCoeff+=(GetrespWave()/150.0f);                      					
					SOUNDS=1;	                                    
	        delay_ms(100);
	        SOUNDS=0;				     
          if(i<2)									  					    										 
					{	EXTI->IMR|=EXTI_Line6;giu=0;}      
				  i++;
          break;					
        }				
      }    		
			OffMeasure();                                  //关闭测量		
			CalibCoeff=CalibCoeff/3;	                     //求三次平均值					
			if((CalibCoeff<600)||(CalibCoeff>800))         //校准值不在600-800，不要 
			{
         USART3_Send_Text("page 校准值无效");	
		     Tjc_End();       			    
				 delay_ms(1000);  
				 delay_ms(1000);
      }
      else
      {
				 uint8_t WriteCoeff[2];
				 				
				 WriteCoeff[0]=CalibCoeff/10;           //写3L校准值  
				 WriteCoeff[1]=CalibCoeff%10;
				 W25QXX_Write(WriteCoeff,2097143,2); 					
      }				
			USART3_Send_Text("page 主菜单");	
		  Tjc_End(); 
      USART3_Send_Text("click b0,1");
		  Tjc_End();
      	
			Battery_pic();                                  //变换介面时,显示电池图标 			
			Tjc_Serial_number(Serial_number_p);
		
      pagex=1;
			win_1=1;
    }
    else if(win_4_1==3)
		{ 
			uint8_t Temp[2];
      USART3_Send_Text("page 定标系数");
			Tjc_End();  
			W25QXX_Read(Temp,2097141,2);   		
			i=Temp[0]; 			
      while(1)
			{
				while(KEY2==0)   
				{                         										
					delay_ms(300);
					if(i>60)
					 i--;
          goto P1;					
				}
				while(KEY3==0)   
				{         				
					delay_ms(300);
					if(i<80)
					 i++;	
          goto P1;				  	
				}
				while(KEY4==0)   
				{ 
					while(!KEY4);	
          g_ui16CalibCoeff = i*10;
					Temp[0]=i;				
					W25QXX_Write(Temp,2097141,1);         
          USART3_Send_Text("page 校准选择");           //返回到定标系数界面
			    Tjc_End();
					USART3_Send_Text("click b2,1");   
					Tjc_End();			
					pagex=4;
					win_4_1=3;
					delay_ms(500);
          return;	   					
				}							
		 P1:
				Tjc_ShowFamat_str_xx("定标系数.n0.val=",i);
				
	    }	
		}
		else if(win_4_1==4)
		{ 		    
      uint8_t Temp[2];      
      USART3_Send_Text("page 定标系数");              //3L定标系数 
			Tjc_End(); 
			W25QXX_Read(Temp,2097143,2);   		
			i=Temp[0];      						  
			while(1)
			{
				while(KEY2==0)   
				{                         										
					delay_ms(300);
					if(i>60)
					  i--;
          goto P2;					
				}
				while(KEY3==0)   
				{         				
					delay_ms(300);
					if(i<80)
					  i++;	
          goto P2;				  	
				}
				while(KEY4==0)   
				{ 
					while(!KEY4);	
          g_ui16CalibCoeff = i*10;             
					Temp[0]=i;					
					W25QXX_Write(Temp,2097143,1);         
          USART3_Send_Text("page 校准选择");           //返回到定标系数界面
			    Tjc_End();
					USART3_Send_Text("click b3,1");   
					Tjc_End();			
					pagex=4;
					win_4_1=4;
					delay_ms(500);
          return;	   					
				}							
		 P2: 
				Tjc_ShowFamat_str_xx("定标系数.n0.val=",i);
				
	    }	
		}
		else if(win_4_1==5)                               //校准选择退出
    {
	 P3:USART3_Send_Text("page 设置1");   
      Tjc_End();			
		  USART3_Send_Text("click b1,1"); 
    	Tjc_End();
			pagex=2;
      win_1_1=2;
      delay_ms(500);			
      return;	  			
    }						
  }
	///////////////////////////////////
  if(pagex==6)                                 
  {
		 u8 n=0;
		 while(1)
		 {	 
			 if(KEY2==0)
			 {						 
				 while(!KEY2);
				 if(n==0)
				 {
					 USART3_Send_Text("click b0,0");   
					 Tjc_End();						       
					 USART3_Send_Text("click b1,1");   
					 Tjc_End();
					 n++;			 
				 }
				 else if(n==1)
				 {
					 USART3_Send_Text("click b1,0");   
					 Tjc_End();						       
					 USART3_Send_Text("click b2,1");   
					 Tjc_End();
					 n++;			  				 
				 }	 
				 else if(n==2)
				 {
					 USART3_Send_Text("click b2,0");   
					 Tjc_End();						       
					 USART3_Send_Text("click b3,1");   
					 Tjc_End();
					 n++;			  				 
				 }
			 }	 
			 else if(KEY3==0)
			 {						 
				 while(!KEY3);
				 if(n==3)
				 {
					 USART3_Send_Text("click b3,0");   
					 Tjc_End();						       
					 USART3_Send_Text("click b2,1");   
					 Tjc_End();
					 n--;			 
				 }
				 else if(n==2)
				 {
					 USART3_Send_Text("click b2,0");   
					 Tjc_End();						       
					 USART3_Send_Text("click b1,1");   
					 Tjc_End();
					 n--;			  				 
				 }	 
				 else if(n==1)
				 {
					 USART3_Send_Text("click b1,0");   
					 Tjc_End();						       
					 USART3_Send_Text("click b0,1");   
					 Tjc_End();
					 n--;				 
				 }
			 } 
			 else if(KEY4==0)
			 {						 
				 while(!KEY4);
         if(n==0)         
         { 
					 Check_Records(Record_number);                //查看该记录        
					 return;	     					 
         }
         else if(n==1) 
         {
					 USART3_Send_Text("page 删除");               //删除该记录 
           Tjc_End();		                              
           USART3_Send_Text("click b4,1");   
           Tjc_End();
					 pagex=7;
					 win_7=1;
           win_7_1_1=1;					 
					 win_7_1_2=1;
					 delay_ms(500);
           return;	   					 
         }
         else if(n==2) 
         {
					 USART3_Send_Text("page 删除");               //删除全部记录 
           Tjc_End();		                              
           USART3_Send_Text("click b4,1");   
           Tjc_End();
					 pagex=7;
					 win_7=1;
					 win_7_1_1=1;	
					 win_7_1_2=2;					
					 delay_ms(500);
           return;	   									                                              
         }				 
				 else if(n==3) 
         {
					 USART3_Send_Text("page 主菜单");            //从历史记录退出     
           Tjc_End();		
		       USART3_Send_Text("click b3,1");   
           Tjc_End();	
					
           Battery_pic();					 
           Tjc_Serial_number(Serial_number_p);            //病历号   					 
           win_1=4;
           pagex=1; 		    

					 delay_ms(500);
					 return;		
         }				 				 
			 }
		 }
	 }		  		
  ////////////////////////////////////////	
  if(pagex==7)     	 
	{	
    if(win_7==1)	  
		{
			if(win_7_1_2==1)               
		  {					
        uint8_t Temp[45];	
        for (i=0;i<45;i++)
          Temp[i]=0;				
				USART3_Send_Text("page 删除中");            //删除该记录 
				Tjc_End();
				Temp[0]=0xC4;
				Temp[1]=35;                    //写默认个人参数 
				Temp[2]=170;
				Temp[3]=60; 	      
				Temp[4]=0xB7;
				Temp[5]=0X45; 
				W25QXX_Write(Temp,Record_number*45-45,45);           
				USART3_Send_Text("page 主菜单");
				Tjc_End();
				USART3_Send_Text("click b0,1"); 
				Tjc_End();
				Tjc_Serial_number(Serial_number_p); 		
				pagex=1;
				win_1=1;
				win_7_1_2=0;			
				return;
      }
			else if(win_7_1_2==2)               
			{  
				u16 j;
				USART3_Send_Text("page 删除中");             //删除全部记录 
				Tjc_End();      						 					
				W25QXX_Erase_Chip();                     
				USART3_Send_Text("t0.txt=\"删除完毕\"");     			
				Tjc_End();	
        u8 Parameters[6]={0xC4,35,170,60,0xB7,0x45}; //写默认个人参数  				
				for(j=0;j<100;j++)			        
					W25QXX_Write(Parameters,j*45,6);          // 					 
				Serial_number_p=1;					
				W25QXX_Write(&Serial_number_p,2097151,1);    //初始化编号
				USART3_Send_Text("page 主菜单");
				Tjc_End();
				USART3_Send_Text("click b0,1"); 
				Tjc_End();
				
        Battery_pic();
				Tjc_Serial_number(Serial_number_p); 					 
				pagex=1;
				win_1=1;			 
				win_7_1_2=0;				 
				return;						
			}			
		}
		else if(win_7==2)	                         //放弃删除该记录    
		{	
			USART3_Send_Text("page 主菜单");
		  Tjc_End();
			
      Battery_pic();
      Tjc_Serial_number(Serial_number_p);			
			USART3_Send_Text("click b3,1");                  
      Tjc_End();
			
      win_7_1_2=0;	
      win_7=0; 			
      pagex=1;
      win_1=4;           
      return;				 
    }   		
  }
	///////////////////////////////////////
	if(pagex==8)
  {
		if(win_6_1_3==1)               
		{
		  USART3_Send_Text("click b0,0");             //退出
      Tjc_End();
      pagex=1;      
			win_1=1;
      USART3_Send_Text("page0.b0.bco=");
      Tjc_data4(2016); 
    	Tjc_End();
      return;				
    }
    else if(win_6_1_3==2)                         //
    {
			USART3_Send_Text("click b1,0");           
		  Tjc_End();     			
      pagex=17; 
			
			delay_ms(500);	
      return;				
    }		
	}
	///////////////////////////////////////
  if(pagex==14)                                    //个人信息
  { 		
		info_n = 7;
		
		while(1)			
	 	{				
			if(KEY2==0)                                  //下                              	
		  {
		  	while(!KEY2);
        Automatic_shutdown=0;  
				if(info_n==1)	
				{
	        USART3_Send_Text("t3.bco=");  
          Tjc_data5(1342);					
	        USART3_Send_Text("n1.bco=");       
					Tjc_data4(2016);
          info_n++;								  					
        }
       	else if(info_n==2)	
				{
	        USART3_Send_Text("n1.bco=");  
          Tjc_data5(1342);					
	        USART3_Send_Text("n2.bco=");       
					Tjc_data4(2016);
          info_n++;								  					
        }
        else if(info_n==3)	
				{
	        USART3_Send_Text("n2.bco=");  
          Tjc_data5(1342);					
	        USART3_Send_Text("n3.bco=");       
					Tjc_data4(2016);
          info_n++;								  					
        }
        else if(info_n==4)	
				{
	        USART3_Send_Text("n3.bco=");  
          Tjc_data5(1342);					
	        USART3_Send_Text("t8.bco=");       
					Tjc_data4(2016);
          info_n++;								  					
        }
        else if(info_n==5)	
				{
	        USART3_Send_Text("t8.bco=");  
          Tjc_data5(1342);	
          USART3_Send_Text("t10.bco=");       
					Tjc_data4(2016);
          info_n++;							        							  					
        }
        else if(info_n==6)	
				{
	        USART3_Send_Text("t10.bco=");  
          Tjc_data5(1342);					
	        USART3_Send_Text("click b0,1");       
					Tjc_End();
          info_n++;								  					
        }		
        else if(info_n==7)	
				{        					
	        USART3_Send_Text("click b0,0");       
					Tjc_End();
          USART3_Send_Text("click b1,1");  
					Tjc_End();
					info_n++;								  					
        }	               
      }	
			if(KEY3==0) 	
			{
				while(!KEY3);
        Automatic_shutdown=0;  
        if(info_n==8)
				{
					USART3_Send_Text("click b1,0");       
					Tjc_End();
					USART3_Send_Text("click b0,1");       
					Tjc_End();
          info_n--;								  									
        }
				else if(info_n==7)				
				{
				  USART3_Send_Text("click b0,0");       
					Tjc_End();				
	        USART3_Send_Text("t10.bco=");       
				  Tjc_data4(2016);
          info_n--;									
        }
        else if(info_n==6)				
				{
					USART3_Send_Text("t10.bco=");       
				  Tjc_data5(1342);
				  USART3_Send_Text("t8.bco=");       
				  Tjc_data4(2016);		     
          info_n--;									
        }
				else if(info_n==5)	
				{
					USART3_Send_Text("t8.bco=");  
          Tjc_data5(1342);					
	        USART3_Send_Text("n3.bco=");       
				  Tjc_data4(2016);
          info_n--;								
				}
				else if(info_n==4)	
				{
					USART3_Send_Text("n3.bco=");  
          Tjc_data5(1342);					
	        USART3_Send_Text("n2.bco=");       
				  Tjc_data4(2016);
          info_n--;								
				}
				else if(info_n==3)	
				{
					USART3_Send_Text("n2.bco=");  
          Tjc_data5(1342);					
	        USART3_Send_Text("n1.bco=");       
				  Tjc_data4(2016);
          info_n--;								
				}
				else if(info_n==2)	
				{
					USART3_Send_Text("n1.bco=");  
          Tjc_data5(1342);					
	        USART3_Send_Text("t3.bco=");       
				  Tjc_data4(2016);
          info_n--;								
				}	        
		 }
		 if(KEY4==0) 	
		 {
			  //u16 i;
				while(!KEY4);
        Automatic_shutdown=0;  
				if(info_n==1)
				{
				  USART3_Send_Text("t3.bco=");
				  Tjc_data5(64520);               	             					
          while(1)              
 	        { 						            
            if(KEY3==0)    
						{
							while(!KEY3);
              Automatic_shutdown=0;              
              USART3_Send_Text("t3.txt=\"男\"");  
             	Tjc_End();
							Screen_data[2]=0x01; 
            }
            else if(KEY2==0)                                     
						{                                               
							while(!KEY2);                                 
              Automatic_shutdown=0;                                        
              USART3_Send_Text("t3.txt=\"女\"");
              Tjc_End();
              Screen_data[2]=0x00; 							
            }
            else if(KEY4==0)
						{							
							while(!KEY4);
              Automatic_shutdown=0;
							USART3_Send_Text("t3.bco=");
					    Tjc_data4(2016); 				    		
						  break;
            }										
				  }
				}	
				else if(info_n==2)
				{					
					i=Screen_data[3];
					
					if(i>252){
						i = 50;
					}
					
          USART3_Send_Text("n1.bco=");
					Tjc_data5(64520);               	
          USART3_Send_Text("n1.val=");
				  Tjc_data4(i);  			
          while(1)              
 	        { 						            
            if(KEY3==0)    
						{							
							delay_ms(200);  
              Automatic_shutdown=0;
              i++;
              USART3_Send_Text("n1.val=");
							Tjc_data4(i);               	
            }
            else if(KEY2==0)                                     
						{                                               							
              delay_ms(200);   						
              Automatic_shutdown=0;                            
              i--;
              USART3_Send_Text("n1.val=");
							Tjc_data4(i);              					
            }
            else if(KEY4==0)
						{							
							while(!KEY4);
              Automatic_shutdown=0;
							USART3_Send_Text("n1.bco=");
					    Tjc_data4(2016);
              Screen_data[3]=i;								
						  break;
            }										
					}
				}	
				else if(info_n==3)
				{				
					i=Screen_data[4];
					
					if(i>252)
					{
						i = 170;
					}
					
          USART3_Send_Text("n2.bco=");
					Tjc_data5(64520);               	
          USART3_Send_Text("n2.val=");
				  Tjc_data4(i);       
          while(1)              
 	        { 						            
            if(KEY3==0)    
						{						
							delay_ms(200); 
              Automatic_shutdown=0;
              i++;
              USART3_Send_Text("n2.val=");
							Tjc_data4(i);               	
            }
            else if(KEY2==0)                                     
						{                                               						
							delay_ms(200); 
              Automatic_shutdown=0;                            
              i--;
              USART3_Send_Text("n2.val=");
							Tjc_data4(i);              					
            }
            else if(KEY4==0)
						{							
							while(!KEY4);
              Automatic_shutdown=0;
							USART3_Send_Text("n2.bco=");
					    Tjc_data4(2016);
              Screen_data[4]=i;								
						  break;
            }										
					}
				}		
				else if(info_n==4)
				{
					i=Screen_data[5];
					
					if(i>252)
					{
						i = 60;
					}
					
          USART3_Send_Text("n3.bco=");
					Tjc_data5(64520);               	
          USART3_Send_Text("n3.val=");
				  Tjc_data4(i);       
          while(1)              
 	        { 						            
            if(KEY3==0)    
						{			
							delay_ms(200); 
              Automatic_shutdown=0;
              i++;
              USART3_Send_Text("n3.val=");
							Tjc_data4(i);               	
            }
            else if(KEY2==0)                                     
						{                                                
             	delay_ms(200); 							
              Automatic_shutdown=0;                            
              i--;
              USART3_Send_Text("n3.val=");
							Tjc_data4(i);              					
            }
            else if(KEY4==0)
						{							
							while(!KEY4);
              Automatic_shutdown=0;
							USART3_Send_Text("n3.bco=");
					    Tjc_data4(2016); 	
              Screen_data[5]=i;				    		
						  break;
            }										
					}
				}		
        else if(info_n==5)
				{
				  USART3_Send_Text("t8.bco=");
				  Tjc_data5(64520);               	             					
          while(1)              
 	        { 						            
            if(KEY3==0)    
						{
							while(!KEY3);
              Automatic_shutdown=0;                
              USART3_Send_Text("t8.txt=\"是\"");  			
             	Tjc_End();
							Screen_data[6]=1;
            }
            else if(KEY2==0)                                     
						{                                               
							while(!KEY2);                                 
              Automatic_shutdown=0;                                        
              USART3_Send_Text("t8.txt=\"否\"");
              Tjc_End();
              Screen_data[6]=0;							
            }
            else if(KEY4==0)
						{							
							while(!KEY4);
              Automatic_shutdown=0;
							USART3_Send_Text("t8.bco=");
					    Tjc_data4(2016);
							//Screen_data[6]=0x00;
						  break;
            }										
				  }
				}
        else if(info_n==6)
        {
					u8 i;	
					USART3_Send_Text("t10.bco=");
					Tjc_data5(64520);               	
          USART3_Send_Text("t10.val=");
				  Tjc_data4(50); 
					//i=AT24C32_RD_Byte((Address)+5);
          while(1)              
 	        {             					
            if(KEY3==0)    
						{
							while(!KEY3);
              Automatic_shutdown=0;              							              							
							if(i==1)     
							{
							  USART3_Send_Text("t10.txt=\"AST\"");  			
             	  Tjc_End();								
								i=2;              							
              }
							else if(i==2)     
							{
							   USART3_Send_Text("t10.txt=\"China\"");  			
             	   Tjc_End();
                 i=3;								           									
              }
						 }	
						 else if(KEY2==0)    
						 {
							while(!KEY2);
              Automatic_shutdown=0;   	
							if(i==3)     
							{
							  USART3_Send_Text("t10.txt=\"AST\"");  			
             	  Tjc_End();
								i=2;               						
              }
							else if(i==2)     
							{
							   USART3_Send_Text("t10.txt=\"ECSC\"");  			
             	   Tjc_End();     
                 i=1; 																	
              }
						} 						
            else if(KEY4==0)
						{							
							while(!KEY4);
              Automatic_shutdown=0;							
							//AT24C32_WR_Byte(((Address)+5),i);  	
							USART3_Send_Text("t10.bco=");
					    Tjc_data4(2016);
							//Screen_data[6]=0x00;
						  break;
            }										
				  }					
        }			
        else if(info_n==7)
				{						
					while(!KEY4);
					Automatic_shutdown=0;						   
					i=Serial_number_p*45-45;                   //病历			        		
					USART3_Send_Text("click b0,0");            //触发个人信息的确认键,发送个人信息
					Tjc_End();
          delay_ms(30);
          u8 j;					
					for(j=0;j<6;j++)
						Screen_data[j]=Screen_data[j+2];         //Screen_data的数据左移2位。
					W25QXX_Write(Screen_data,i,6);			
					USART3_Send_Text("page 设置1");   
					Tjc_End();					
					win_1_1=1;
					pagex=2;
					USART3_Send_Text("click b0,1");   
					Tjc_End();						
					return;          						
			  }					
				else if(info_n==8)
				{	
          u8 i;					
					while(!KEY4);
					Automatic_shutdown=0;
					USART3_Send_Text("page 设置1");   
					Tjc_End();					
					win_1_1=1;
					pagex=2;					
					USART3_Send_Text("click b0,1");   
					Tjc_End();
          for(i=0;i<10;i++)
					{
						Screen_data[i]=0;
          }
          delay_ms(500);					
					return;				  
			  }								
			}	
      pagex=2;      			    
    }	
  }
	//////////////////////////////////
	if(pagex==16)
	{	
      USART3_Send_Text("page 测试中");                     //肺功能
			Tjc_End();			
			s_bMeasureFinished = false;
			s_bUserStartMeasure = false;
                                            //电池图标;
			Battery_pic();                                       //变换介面时,显示电池图标 	  	
			Tjc_Serial_number(Serial_number_p);   	
      EXTI->IMR|=EXTI_Line6; 				
						                                         
			Q4_CON=0;   
      Q4ConWacth(7,0);			
		  
			ceshi_on=1;     									
			delay_ms(100);
			giu=0;     
			Against1 = 0;
			Done=0;	 	
  }	

  if(pagex==20)                                 //按OK键，从关于界面退出		
  {	
		USART3_Send_Text("page 设置1");  
    Tjc_End();
		USART3_Send_Text("click b3,1");             
  	Tjc_End();		
	  pagex=2;
		win_1_1=4;
		delay_ms(500);
		return;  	
	}		
} 

/////////查看历史记录/////// 
//Record_number:查看该记录  
///////////////////////////
void Check_Records(u16 Record_number)   
{
  uint8_t Left=0;
  uint8_t Right=0;	
	USART3_Send_Text("page 历史数据");                 //查看该记录    			
	Tjc_End(); 
  Ce_data(Record_number);                           //测量值 		
  P_value(Record_number);                           //预计值   
  while(1)		
  {				   		
	 if(KEY4==0)
	 {
		 while(!KEY4);	
		 USART3_Send_Text("page 主菜单");	
		 Tjc_End(); 
		 delay_ms(100);
     USART3_Send_Text("click b3,1");
		 Tjc_End(); 
		                             	
		 Battery_pic();		 
     pagex=1;
		 
		 win_1=4;		 
		 Tjc_Serial_number(Serial_number_p);                //病历号
     	 
		 return;		 					
	 }	
	 
   if((KEY2==0)&&(Left==0)&&(Right==0)) 
	 {	
		 if(Record_number<Serial_number_p)              //不能查看(还未吹的)当前编号的曲线数据 
		 {
		   uint16_t dataLen;   
			 while(!KEY2);
			 u8 dataLentemp[2];      
			 u8 w25QXX[50];
       uint8_t fvcflowWave[1000];                                //fvc和flow流量数据暂存
       //uint16_t fvcWaveh[700];     //500                          
			 //uint16_t flowWaveh[700];         			 
			 W25QXX_Read(dataLentemp,Record_number*6144,2);            //读数据长度  
       dataLen=100*dataLentemp[0]+dataLentemp[1];                //数据长度	 
			 W25QXX_Read(fvcflowWave,Record_number*6144+2,dataLen*2);  //读fvc流数据，一个16位数据，分为2个8位数据存储 
       //for(i=0,j=0;i<=dataLen*2;i+=2,j++)                        //把fvc数据合2为1
         //fvcWaveh[j]=100*fvcflowWave[i]+fvcflowWave[i+1]; 				 
			 W25QXX_Read(fvcflowWave,Record_number*6144+3072,dataLen*2);  //读pef流数据   			 
			 //for(i=0,j=0;i<=dataLen*2;i+=2,j++)  
         //flowWaveh[j]=100*fvcflowWave[i]+fvcflowWave[i+1];		    //把flow数据合2为1   	 
			 W25QXX_Read(w25QXX,Record_number*45-45,45);                //读fvc，pef数据，为调用什么曲线做判断
			 u16 peftemp,fvctemp; 
			 fvctemp=100*w25QXX[6]+w25QXX[7];
			 peftemp=100*w25QXX[10]+w25QXX[11];			 
			 if(dataLen<350)
			 {
				 if((peftemp==0)&&(fvctemp==0))                             //等于零，没曲线显示 
				 {
					 USART3_Send_Text("page 曲线3");                  
					 Tjc_End();
				 }  	 
				 else if((peftemp<=400)&&(fvctemp<400))
				 {	
					 USART3_Send_Text("page 曲线3");                  
					 Tjc_End();															 
				 }   
				 else if(((peftemp>400)&&(peftemp<=1000))&&(fvctemp<=400))
				 {	
					 USART3_Send_Text("page 曲线6");                  
					 Tjc_End();                                                      	 
				 }		
				 else if(((peftemp>1000)&&(peftemp<=1500))&&(fvctemp<=400))
				 {	
					 USART3_Send_Text("page 曲线7");                  
					 Tjc_End();                                                   
				 }		
				 else if(((peftemp>400)&&(peftemp<=1000))&&(fvctemp<=600))
				 {	
					 USART3_Send_Text("page 曲线8");                  
					 Tjc_End();                                                   	 					  
				 }					 
				 else if((peftemp<=500)&&(fvctemp>400)&&(fvctemp<=800))
				 {
					 USART3_Send_Text("page 曲线10");                  
					 Tjc_End();					 
				 }
				 else if((peftemp<=500)&&(fvctemp>800)&&(fvctemp<=1200))      			
				 {   
					 USART3_Send_Text("page 曲线11");                  
					 Tjc_End(); 					 		
				 }			
				 else if(((peftemp>400)&&(peftemp<=600))&&((fvctemp>400)&&(fvctemp<=1200)))    
				 {
					 USART3_Send_Text("page 曲线5");                  
					 Tjc_End();  					 
				 }
				 else if((peftemp<=400)&&(fvctemp>1000)&&(fvctemp<=1500))      			
				 {   
					 USART3_Send_Text("page 曲线11");                  
					 Tjc_End();					
				 }
				 else if(((peftemp>600)&&(peftemp<=1000))&&(fvctemp<=600))    
				 {
					 USART3_Send_Text("page 曲线8");                  
					 Tjc_End();					 	
				 }
				 else
				 {
					 USART3_Send_Text("page 曲线5");                  
					 Tjc_End(); 								 		
				 }
			 }
       else if((dataLen>350)&&(dataLen<=500))             
       {
			   USART3_Send_Text("page 曲线12");                  
				 Tjc_End(); 				       				
       }
       else if(dataLen>500)
       {
				 USART3_Send_Text("page 曲线13");                  
				 Tjc_End(); 				  
       }				       				 
			 Right=1;
			 
	   }	 
	 }
	
	 if((KEY3==0)&&(Right==1)&&(Left==0))
	 { 	 
			while(!KEY3);
			USART3_Send_Text("page 历史数据");	
			Tjc_End(); 	
			USART3_Send_Text("click b0,1");                          
			Tjc_End();	 
			Ce_data(Record_number);		 
			P_value(Record_number);        //预计值				
			
		  Right=0;
		  Left=0;
		  delay_ms(500);   	 
	 }
   else if((KEY2==0)&&(Right==0)&&(Left==1))   
	 {
		  while(!KEY2);
			USART3_Send_Text("page 历史数据");	
			Tjc_End(); 	
			USART3_Send_Text("click b0,1");                          
			Tjc_End();	 
			Ce_data(Record_number);		 
			P_value(Record_number);        //预计值				
		
		  Right=0;
		  Left=0;
		  delay_ms(500);   	 
   }
	 
	 if((KEY3==0)&&(Left==0)&&(Right==0))
	 {
			u8 w25QXX[50];
      u8 *p=w25QXX;		 
			while(!KEY2);		
			USART3_Send_Text("page 历史记录");	
			Tjc_End(); 	   							 
//			USART3_Send_Text("n0.val=");                            			
//			USART3_Send_Byte(Record_number/10+0X30);
//			USART3_Send_Byte(Record_number%10+0X30); 	 
//			Tjc_End();  
		  Tjc_ShowFamat_str_xx("n0.val=",Record_number);					//显示病历号   
		 
			W25QXX_Read(w25QXX,Record_number*45-45,45);  
		  if(*p==0xC4)                                            //读个人信息性别    
				 USART3_Send_Text("t4.txt=\"男\"");						 		
			else if(*p==0xC5)    
				 USART3_Send_Text("t4.txt=\"女\"");			        	          
			Tjc_End();                               	      		      			

      Tjc_str_xxx("n1.val=",*(p+1) ); //读个人信息年龄 
			

      Tjc_str_xxx("n2.val=",*(p+2) ); //读个人信息身高    
			

      Tjc_str_xxx("n3.val=",*(p+3) ); //读个人信息体重 	

			if(*(p+4)==0xCA)	                                       //读个人信息吸烟  
				USART3_Send_Text("t9.txt=\"是\"");                        			               			
			else if(*(p+4)==0xB7)	
				USART3_Send_Text("t9.txt=\"否\"");  								
			Tjc_End();	                                         	
			if(*(p+5)==0x45)					 
				USART3_Send_Text("t10.txt=\"ECSC\"");                  //2=广州呼吸疾病研究所,1=ECSC,3=ATS                                           
			else if(*(p+5)==2)   				      	
				USART3_Send_Text("t10.txt=\"China\"");  								
			Tjc_End();	
			
			Left=1;
			delay_ms(500);
		}	
	}	  		
}

///////////////////历史回看数据////////////////////
///////////////////Serial：编号////////////////
void Ce_data(u8 Serial)
{
	u8 w25QXX[50];
	u8 *p=w25QXX;
	u16 i,l;
  i=Serial*45-45;
  USART3_Send_Text("click b0,1");                          
  Tjc_End();	  	    	                        								         
	W25QXX_Read(w25QXX,i,45);                        //读
	l=256*(*(p+39))+(*(p+40));
	USART3_Send_Text("n5.val=");                      //年        

	Tjc_data4(l);
	
	l=(*(p+41));	//月		
		Tjc_ShowFamat_str_xx("n4.val=",l);	
	
	l=(*(p+42));	//日		
	  Tjc_ShowFamat_str_xx("n3.val=",l);	
	
  l=(*(p+43));	//时	
    Tjc_ShowFamat_str_xx("n2.val=",l);	
	
	l=(*(p+44));	//分				
    Tjc_ShowFamat_str_xx("n1.val=",l);

	//////////////////fvc测试值//////////////////////
  l=100*(*(p+6))+(*(p+7));	
  if(l<100)                                 //fvc
	{
		USART3_Send_Text("历史数据.n11.val=");		
		USART3_Send_Byte(0+0x30); 		
		Tjc_End();  
		USART3_Send_Text("历史数据.n14.val=");		
		USART3_Send_Byte(l/10+0X30); 			
		USART3_Send_Byte(l%10+0X30); 	
		Tjc_End();  				
	}
	else if((l>=100)&&(l<=800))
	{  
		USART3_Send_Text("历史数据.n11.val=");
		USART3_Send_Byte(l/1000+0X30); 	
		USART3_Send_Byte((l/100)%10+0X30); 							
		Tjc_End();  
		USART3_Send_Text("历史数据.n14.val=");		
		USART3_Send_Byte((l%100)/10+0X30); 			
		USART3_Send_Byte(l%10+0X30); 	
		Tjc_End();  							
	}
	else if(l>800)                          //显示红色字    
	{
		USART3_Send_Text("历史数据.n11.val=");
		USART3_Send_Byte(l/1000+0X30); 	
		USART3_Send_Byte((l/100)%10+0X30); 							
		Tjc_End();  
		USART3_Send_Text("历史数据.n14.val=");		
		USART3_Send_Byte((l%100)/10+0X30); 			
		USART3_Send_Byte(l%10+0X30); 	
		Tjc_End(); 
		USART3_Send_Text("n11.pco=");		               
		Tjc_data5(63488); 
		USART3_Send_Text("n14.pco=");			
		Tjc_data5(63488);
		USART3_Send_Text("t27.pco=");
		Tjc_data5(63488);
		USART3_Send_Text("t7.pco=");
		Tjc_data5(63488);
		USART3_Send_Text("n0.pco=");
		Tjc_data5(63488); 
		USART3_Send_Text("t12.pco=");
		Tjc_data5(63488);			
  }
	///////////////fev1//////////////////////////////////////
	l=100*(*(p+8))+(*(p+9));
	if(l<1000)
  {		
		USART3_Send_Text("n26.val="); 
    USART3_Send_Byte(l/100+0X30); 								
		Tjc_End();	
		USART3_Send_Text("n27.val=");		
		USART3_Send_Byte((l%100)/10+0X30); 		
		USART3_Send_Byte(l%10+0X30); 			
		Tjc_End();
	}	
	else
	{
		USART3_Send_Text("n26.val=");
		USART3_Send_Byte(l/1000+0X30); 	
		USART3_Send_Byte((l/100)%10+0X30); 							
		Tjc_End();  
		USART3_Send_Text("n27.val=");		
		USART3_Send_Byte((l%100)/10+0X30); 			
		USART3_Send_Byte(l%10+0X30); 	
		Tjc_End();
	}		
	//////////////////////pef/////////////////////////////
	l=100*(*(p+10))+(*(p+11));   
	if(l<1000)
  {		
		USART3_Send_Text("n16.val=");                     
		USART3_Send_Byte(l/100+0X30); 					
		Tjc_End();	
		USART3_Send_Text("n17.val=");		
		USART3_Send_Byte((l%100)/10+0X30); 		
		USART3_Send_Byte(l%10+0X30); 					
		Tjc_End();
	}	
	else if((l>=1000)&&(l<1400))   
	{
		USART3_Send_Text("n16.val=");                    
		USART3_Send_Byte(l/1000+0X30); 	
		USART3_Send_Byte((l/100)%10+0X30); 	 		
		Tjc_End();	
		USART3_Send_Text("n17.val=");		
		USART3_Send_Byte((l%100)/10+0X30); 		
		USART3_Send_Byte(l%10+0X30); 				
		Tjc_End();    
  }	
	else if(l>=1400)
	{
		USART3_Send_Text("n16.val=");
		USART3_Send_Byte(l/1000+0X30); 	
		USART3_Send_Byte((l/100)%10+0X30); 							
		Tjc_End();  
		USART3_Send_Text("n17.val=");		
		USART3_Send_Byte((l%100)/10+0X30); 			
		USART3_Send_Byte(l%10+0X30); 	
		Tjc_End(); 
		USART3_Send_Text("n16.pco=");		                     
		Tjc_data5(63488); 
		USART3_Send_Text("n17.pco=");			
		Tjc_data5(63488);
		USART3_Send_Text("t32.pco=");
		Tjc_data5(63488);
		USART3_Send_Text("t13.pco=");
		Tjc_data5(63488);    
		USART3_Send_Text("n8.pco=");
		Tjc_data5(63488);
		USART3_Send_Text("t17.pco=");
		Tjc_data5(63488); 		
  }
	//////////////FEV1/FVC/////////////////////
	l=*(p+12);      
	USART3_Send_Text("n10.val=");
	USART3_Send_Byte(l/100+0x30);
	USART3_Send_Byte((l%100)/10+0X30);       			
	USART3_Send_Byte(l%10+0X30);         		
	Tjc_End();
	//////////////fef25//////////////////////////
	l=100*(*(p+13))+(*(p+14));      
	if(l<1000)
  {		
		USART3_Send_Text("n18.val=");                     
		USART3_Send_Byte(l/100+0X30); 				
		Tjc_End();	
		USART3_Send_Text("n19.val=");		
		USART3_Send_Byte((l%100)/10+0X30); 		
		USART3_Send_Byte(l%10+0X30); 				
		Tjc_End();
	}	
	else
	{
		USART3_Send_Text("n18.val=");                    
		USART3_Send_Byte(l/1000+0X30); 	
		USART3_Send_Byte((l/100)%10+0X30); 		 		
		Tjc_End();	
		USART3_Send_Text("n19.val=");		
		USART3_Send_Byte((l%100)/10+0X30); 		
		USART3_Send_Byte(l%10+0X30); 				
		Tjc_End();    
  }	
	//////////////fef50/////////////////////
  l=100*(*(p+15))+(*(p+16));  
	if(l<1000)
  {		
		USART3_Send_Text("n20.val=");                     
	 	USART3_Send_Byte(l/100+0X30);  					
		Tjc_End();	
		USART3_Send_Text("n21.val=");		
	  USART3_Send_Byte((l%100)/10+0X30); 		
		USART3_Send_Byte(l%10+0X30); 	
		Tjc_End();
	}	
	else
	{
		USART3_Send_Text("n20.val=");                    
		USART3_Send_Byte(l/1000+0X30); 	
		USART3_Send_Byte((l/100)%10+0X30);  		
		Tjc_End();	
		USART3_Send_Text("n21.val=");		
		USART3_Send_Byte((l%100)/10+0X30); 		
		USART3_Send_Byte(l%10+0X30); 			
		Tjc_End();    
  }		
	//////////////fef75///////////////////
  l=100*(*(p+17))+(*(p+18));  
	if(l<1000)
  {		
		USART3_Send_Text("n22.val=");                     
		USART3_Send_Byte(l/100+0X30); 						
		Tjc_End();	
		USART3_Send_Text("n23.val=");		
		USART3_Send_Byte((l%100)/10+0X30); 		
		USART3_Send_Byte(l%10+0X30); 		
		Tjc_End();
	}	
	else
	{
		USART3_Send_Text("n22.val=");                    
		USART3_Send_Byte(l/1000+0X30); 	
		USART3_Send_Byte((l/100)%10+0X30);   		 		
		Tjc_End();	
		USART3_Send_Text("n23.val=");		
		USART3_Send_Byte((l%100)/10+0X30); 		
		USART3_Send_Byte(l%10+0X30); 	
		Tjc_End();    
  }			
	////////////fef2575/////////////////////////
  l=100*(*(p+19))+(*(p+20));  
	if(l<1000)
  {		
		USART3_Send_Text("n24.val=");                     
		USART3_Send_Byte(l/100+0X30); 						
		Tjc_End();	
		USART3_Send_Text("n25.val=");		
		USART3_Send_Byte((l%100)/10+0X30); 		
		USART3_Send_Byte(l%10+0X30); 			
		Tjc_End();
	}	
	else
	{
		USART3_Send_Text("n24.val=");                    
		USART3_Send_Byte(l/1000+0X30); 	
		USART3_Send_Byte((l/100)%10+0X30);   	 		
		Tjc_End();	
		USART3_Send_Text("n25.val=");		
		USART3_Send_Byte((l%100)/10+0X30); 		
		USART3_Send_Byte(l%10+0X30); 			
		Tjc_End();    
  }		
	
	///////////////fev3//////////////////////////////////////
	l=100*(*(p+21))+(*(p+22));
	if(l<1000)
  {		
		USART3_Send_Text("n30.val="); 
    USART3_Send_Byte(l/100+0X30); 								
		Tjc_End();	
		USART3_Send_Text("n31.val=");		
		USART3_Send_Byte((l%100)/10+0X30); 		
		USART3_Send_Byte(l%10+0X30); 			
		Tjc_End();
	}	
	else
	{
		USART3_Send_Text("n30.val=");
		USART3_Send_Byte(l/1000+0X30); 	
		USART3_Send_Byte((l/100)%10+0X30); 							
		Tjc_End();  
		USART3_Send_Text("n31.val=");		
		USART3_Send_Byte((l%100)/10+0X30); 			
		USART3_Send_Byte(l%10+0X30); 	
		Tjc_End();
	}	
	
	///////////////fev6//////////////////////////////////////
	l=100*(*(p+23))+(*(p+24));
	if(l<1000)
  {		
		USART3_Send_Text("n32.val="); 
    USART3_Send_Byte(l/100+0X30); 								
		Tjc_End();	
		USART3_Send_Text("n33.val=");		
		USART3_Send_Byte((l%100)/10+0X30); 		
		USART3_Send_Byte(l%10+0X30); 			
		Tjc_End();
	}	
	else
	{
		USART3_Send_Text("n32.val=");
		USART3_Send_Byte(l/1000+0X30); 	
		USART3_Send_Byte((l/100)%10+0X30); 							
		Tjc_End();  
		USART3_Send_Text("n33.val=");		
		USART3_Send_Byte((l%100)/10+0X30); 			
		USART3_Send_Byte(l%10+0X30); 	
		Tjc_End();
	}
	
}

////////////历史回看的预计值/////////////  
void P_value(u8 Serial)
{
	u8 w25QXX[50];
	u8 *p=w25QXX;
	u16 l,i;
  i=Serial*45-45;	
	W25QXX_Read(w25QXX,i,45);                            //读fev预计值	
	l=100*(*(p+25))+(*(p+26)); 
	USART3_Send_Text("n0.val=");                          
	Tjc_data4(l);	
	
	l=100*(*(p+27))+(*(p+28));                              //fev1预计值		
	USART3_Send_Text("n7.val=");                          
	Tjc_data4(l);	
	
	l=100*(*(p+29))+(*(p+30)); 	                           //pef预计值		
	USART3_Send_Text("n8.val=");                          
	Tjc_data4(l);	
	
	l=100*(*(p+31))+(*(p+32)); 	                            //fpf25预计值		 
	USART3_Send_Text("n9.val=");                          
  Tjc_data4(l);	
	
	l=100*(*(p+33))+(*(p+34));                             //fpf50预计值	
	USART3_Send_Text("n12.val=");    
  Tjc_data4(l);	
	
	l=100*(*(p+35))+(*(p+36));                //fpf75预计值		
	USART3_Send_Text("n13.val=");   
  Tjc_data4(l);
	
	l=100*(*(p+37))+(*(p+38));                //fpf2575预计值		
	USART3_Send_Text("n15.val=");                          
  Tjc_data4(l);
}

///////////////////////////
void Tjc_data5(u16 data)                        
{
	USART3_Send_Byte(data/10000+0x30);      
  USART3_Send_Byte((data%10000)/1000+0x30);              
  USART3_Send_Byte((data%1000)/100+0x30);           
  USART3_Send_Byte((data%100)/10 +0x30);
	USART3_Send_Byte(data%10+0x30);
 	Tjc_End();             							
}

void Tjc_data4_withoutEnd(u16 data)                        
{	  
  USART3_Send_Byte(data/1000+0x30);              
  USART3_Send_Byte((data%1000)/100+0x30);           
  USART3_Send_Byte((data%100)/10 +0x30);
	USART3_Send_Byte(data%10+0x30);            							
}

void Tjc_data4(u16 data)                        
{	 
	Tjc_data4_withoutEnd(data);
 	Tjc_End();             							
}

void Tjc_str_xxx(char *text,uint16_t value)
{
	 USART3_Send_Text(text);	 
	 USART3_Send_Byte(value/100+0x30);   
	 USART3_Send_Byte((value%100)/10+0x30);		 
	 USART3_Send_Byte(value%10+0x30);		 
	 Tjc_End();	
}

void Tjc_Serial_number(u8 i)                         //显示病历号      
{

	Tjc_str_xxx("n6.val=",i);	
}

void Tjc_ShowFamat_str_0_xx(char *text,uint16_t value)
{
		USART3_Send_Text(text);		 
		USART3_Send_Byte(0+0x30); 				
		USART3_Send_Byte(value/10+0X30); 			
		USART3_Send_Byte(value%10+0X30); 	
		Tjc_End(); 
}

void Tjc_ShowFamat_str_xx(char *text,uint16_t value)
{
		USART3_Send_Text(text);	
		USART3_Send_Byte(value/10+0X30);
		USART3_Send_Byte(value%10+0X30);
		Tjc_End();
}
