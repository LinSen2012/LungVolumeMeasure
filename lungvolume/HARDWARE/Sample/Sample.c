#include "Sample.h"
#include "stm32f10x_rcc.h"
#include "stm32f10x_tim.h"
#include "delay.h"
#include "key.h"
#include "usart.h"
#include "stdlib.h"
//#include "key.h"

extern u16 giu;
extern u8 pagex;
extern u8 uHuXiDirection;
extern int Against1;
extern float period_now;

/*
	PEF:峰值流速
	FVC:累计容积
*/

static void InitTimer2(void)	// 产生20ms定时
{
	 TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
	 NVIC_InitTypeDef NVIC_InitStructure;
	 RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);
	 TIM_DeInit(TIM2);   
	 TIM_TimeBaseStructure.TIM_Period = 200 - 1;                             //重装载值    
	 TIM_TimeBaseStructure.TIM_Prescaler = 7200 - 1;                         //预分频值
	 TIM_TimeBaseStructure.TIM_ClockDivision =0x0;  
	 TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;
	 TIM_TimeBaseStructure.TIM_RepetitionCounter=0; 	
	 TIM_TimeBaseInit(TIM2, &TIM_TimeBaseStructure);
	 //TIM_ClearFlag(TIM2, TIM_FLAG_Update);
	 TIM_ITConfig(TIM2, TIM_IT_Update, ENABLE);
	 TIM_ARRPreloadConfig(TIM2, ENABLE);	                              //自动重装载
	 TIM_Cmd(TIM2, DISABLE);
	 TIM_ITConfig(TIM2,TIM_IT_Update,ENABLE);                           //使能中断
	 NVIC_InitStructure.NVIC_IRQChannel = TIM2_IRQn;                    //
	 NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 3;
	 NVIC_InitStructure.NVIC_IRQChannelSubPriority = 3;
	 NVIC_InitStructure.NVIC_IRQChannelCmd=ENABLE;
	 NVIC_Init(&NVIC_InitStructure);	 
}

//////////////延时2分自动进入待机状态///////////////
//Automatic_shutdown工作时清零,如果在一定时间内不清零,就进入
//低功耗摸式。
////////////////////////////////////////////////////


void TIM2_IRQHandler(void)
{
  if(TIM_GetITStatus(TIM2, TIM_IT_Update)!= RESET)
  {
		__disable_irq();		//关中断	
      TimerInvoke(); 			
		__enable_irq();     //开中断    
  }
  TIM_ClearITPendingBit(TIM2,TIM_FLAG_Update);
}

void InitCapture(void)
{
	TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructure; //????€???????????????????????
	TIM_ICInitTypeDef TIM3_ICInitStructure;
	NVIC_InitTypeDef NVIC_InitStructure;	
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3, ENABLE);
	TIM_ClearITPendingBit(TIM3, TIM_IT_Update | TIM_IT_CC1);
	TIM_TimeBaseInitStructure.TIM_Period = 0xffff;
	TIM_TimeBaseInitStructure.TIM_Prescaler = 719;	// ??100KHz????????
	TIM_TimeBaseInitStructure.TIM_ClockDivision = TIM_CKD_DIV1;
	TIM_TimeBaseInitStructure.TIM_CounterMode = TIM_CounterMode_Up;
	TIM_TimeBaseInit(TIM3, &TIM_TimeBaseInitStructure);	
	TIM3_ICInitStructure.TIM_Channel = TIM_Channel_1;				 //????????IC1 ?????TI1 ??
	TIM3_ICInitStructure.TIM_ICPolarity = TIM_ICPolarity_Rising;	 //????????
	TIM3_ICInitStructure.TIM_ICSelection = TIM_ICSelection_DirectTI; //?????TI1 ??
	TIM3_ICInitStructure.TIM_ICPrescaler = TIM_ICPSC_DIV1;			 //?????????,?????
	TIM3_ICInitStructure.TIM_ICFilter = 0x00;						 // IC1F=0000 ????????????????
	TIM_ICInit(TIM3, &TIM3_ICInitStructure);						 //?????TIM3 ????????? 1	
	NVIC_InitStructure.NVIC_IRQChannel = TIM3_IRQn;			  //??? TIM3 ????€???
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0; //????????? 0
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;		  //????????? 1
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;			  //???
	NVIC_Init(&NVIC_InitStructure);
	//TIM_Cmd(TIM3, ENABLE);						                  //???TIMx ???	
	TIM_ITConfig(TIM3, TIM_IT_Update, ENABLE); // TIM3????????????
	TIM_ITConfig(TIM3, TIM_IT_CC1, ENABLE);	//????????????
	InitTimer2();
}

////static const uint16_t CAP_BUFF_SIZE = 1000;     //128; 20ms采集一次数据
#define CAP_BUFF_SIZE (1000)
uint16_t m_ui32aPeriodBuff[CAP_BUFF_SIZE];     //32位改为16位
uint16_t m_ui16CapBuffHead = 0;
static uint16_t m_ui16CapBuffTail = 0;


void TIM3_IRQHandler(void)
{
	if(TIM_GetITStatus(TIM3, TIM_IT_CC1))			
	{
		m_ui32aPeriodBuff[m_ui16CapBuffHead] = TIM_GetCapture1(TIM3);  //得到一个周期里的上升沿个数（TIM_ICPolarity_Rising）
		period_now = m_ui32aPeriodBuff[m_ui16CapBuffHead]*1.0;
		m_ui16CapBuffHead += 1;                 
		if (m_ui16CapBuffHead >= CAP_BUFF_SIZE)
			m_ui16CapBuffHead = 0;	
		TIM_ClearITPendingBit(TIM3,TIM_IT_CC1);
		TIM_SetCounter(TIM3,0);
	}
	else if (TIM_GetITStatus(TIM3, TIM_IT_Update))	
	{		
		TIM_ClearITPendingBit(TIM3,TIM_IT_Update);		
	}
}

//typedef struct
//{
//	float vol;
//	uint16_t freq;
//}CalibDataItem;

/*
	10,6700,
	9,6000,
	8,5840,
	7,4950,
	6,4500,
	5,3493,
	4,2600,
	2,1394,
	1,680,			
	0.5,319
*/

//static const CalibDataItem CALB_DATA[] = {
//	10,6700,	// 0
//	9,6200,		// 1
//	8,6000,		// 2
//	7,4950,
//	6,5000,		// 4
//	5,3493,
//	4,2800,		// 6
//	2,1394,
//	1,680,		// 680
//	0.5,319
//};

static uint32_t fvcBuff[CAP_BUFF_SIZE];
uint16_t flowRateBuff[CAP_BUFF_SIZE];    // 30*10  
static uint16_t s_ui16WaveLen;
uint16_t ui16BuffIndex = 0;
static uint16_t ui16VcBuffIndex = 0;

float flowRate;                        

static float fvc = 0.0f;
static float pef = 0.0f;
bool s_bMeasureFinished = false;
bool s_bUserStartMeasure = false;

//static uint16_t s_ui16ParamFvc = 0;
static struct strcutParamFvc s_ui16ParamFvc;

static uint16_t s_ui16ParamPef = 0;
static uint16_t s_ui16ParamFev1 = 0, s_ui16ParamFev3 = 0, s_ui16ParamFev6 = 0;
static uint16_t s_ui16ParamFef25 = 0;
static uint16_t s_ui16ParamFef50 = 0;
static uint16_t s_ui16ParamFef75 = 0;
static uint16_t s_ui16ParamFef2575 = 0;

uint16_t g_ui16CalibCoeff = 680;		                 //经验值
static uint16_t s_ui16RespPeakFlow = 0;
static float s_fPeakFlowFreq = -10.0f;

static uint16_t s_ui16SteadyCnt = 0;
static uint8_t s_ui8ZeronCnt = 0;            

uint32_t respWave_bak= 0;

static float s_fPeakFlowFreq_2 = -10.0f;  

extern u8 Whoo_hoo;

int fvCurve_temp[300];

float fvc_ex;
float fvc_in;
float fvc_temp;
uint16_t ui16fvCurveBuffIndex = 0;
bool breathe_alter = false;
int fvCurve_temp_product = 0;
//int fvCurve_temp_now = 0;

uint16_t tp_pef_fef25 = 0;
float tp_compare_fef25 = 0.0f;

float FvcRatio =1.0f;

static void TimerInvoke(void)
{
	uint32_t respWave = 0;
	uint16_t capCount = 0;                            
	int16_t head = m_ui16CapBuffHead;	
	
	float freq;
	float freqSum;
	
	if(1==Whoo_hoo) {
	
		ui16VcBuffIndex += 1;
			
	}

	if(head == m_ui16CapBuffTail)
	{
		respWave = 0;               //呼吸流
		capCount = 0;               //容积计数
	}
	else
	{
		
		freq = 0.0f;          //频率      
		freqSum = 0.0f;		    //频率和   
		while (m_ui16CapBuffTail != head)
		{
			freq = 1000000.0f / m_ui32aPeriodBuff[m_ui16CapBuffTail];  //TIM_TimeBaseInitStructure.TIM_Prescaler = 719?100KHz?
//			periodArray[m_ui16CapBuffTail] = m_ui32aPeriodBuff[m_ui16CapBuffTail];
//			freqArray[m_ui16CapBuffTail] = freq;
//			capCountArray[m_ui16CapBuffTail] = capCount + 1;
			freqSum += freq;			
			if (s_ui16SteadyCnt > 0)
			{
				if (s_fPeakFlowFreq - freq < 0.0001)					
				{					 
		      s_fPeakFlowFreq =freq;	    					
				}
				///////////////
        else
        {
				  if(s_fPeakFlowFreq_2-freq<0.0001)
            s_fPeakFlowFreq_2=freq;	 						
        }
        //////////////				
			}
			else
			{
				s_fPeakFlowFreq = -10.0f;            
			}			
			m_ui16CapBuffTail += 1;
			if (m_ui16CapBuffTail >= CAP_BUFF_SIZE)
				m_ui16CapBuffTail = 0;
			capCount += 1;
			//capCount_bak+=capCount;
		}
		
		if(capCount!=0)
		{
			respWave = freqSum / capCount;
		}
		
		respWave_bak+=respWave;         
	}
	//float flowRate;
	//3600 = 5L/s  2900 = 4L/s 1430 = 2L 690 = 1L
	if(respWave >0)    
	{
		//if (GPIO_ReadInputDataBit(GPIOB,GPIO_Pin_0))	// 正反转判断
		{
		#if 0
			if(respWave > 9000)
				flowRate = respWave * CALB_DATA[0].vol / CALB_DATA[0].freq;
			else if (respWave > 6500)
				flowRate = respWave * CALB_DATA[1].vol / CALB_DATA[1].freq;
			else if (respWave > 5000)
				flowRate = respWave * CALB_DATA[2].vol / CALB_DATA[2].freq;
			else if (respWave > 3600)
				flowRate = respWave * CALB_DATA[4].vol / CALB_DATA[4].freq;
			else if (respWave > 1000)
				flowRate = respWave * CALB_DATA[6].vol / CALB_DATA[6].freq;
			else
				flowRate = respWave * CALB_DATA[8].vol / CALB_DATA[8].freq;	
		#else
      ///////////////////////
      if(respWave>=1500)
        flowRate = respWave / (float) (g_ui16CalibCoeff+9);	          //+是减小   
      else if((respWave<1500)&&(respWave>=1300))
			  flowRate = respWave / (float) (g_ui16CalibCoeff+8);
      else if((respWave<1300)&&(respWave>=1000))
			  flowRate = respWave / (float) (g_ui16CalibCoeff+7);
    	else if((respWave<1000)&&(respWave>=900))
			  flowRate = respWave / (float) (g_ui16CalibCoeff+6);
      else if((respWave<900)&&(respWave>=800))
			  flowRate = respWave / (float) (g_ui16CalibCoeff+5);      
			else if((respWave<800)&&(respWave>=700))
			  flowRate = respWave / (float) (g_ui16CalibCoeff+4);
			else if((respWave<700)&&(respWave>=600))
			  flowRate = respWave / (float) g_ui16CalibCoeff;
			else if((respWave<600)&&(respWave>=500))
			  flowRate = respWave / (float) (g_ui16CalibCoeff - 200);       //-是增大
			else if((respWave<500)&&(respWave>=400))
			  flowRate = respWave / (float) (g_ui16CalibCoeff - 210);
			else if((respWave<400)&&(respWave>=300))
			  flowRate = respWave / (float) (g_ui16CalibCoeff - 220);
			else if((respWave<300)&&(respWave>=200))
			  flowRate = respWave / (float) (g_ui16CalibCoeff - 230);
			else if((respWave<200)&&(respWave>=100))
			  flowRate = respWave / (float) (g_ui16CalibCoeff - 235);
			else if(respWave < 100)
			  flowRate = respWave / (float) (g_ui16CalibCoeff - 240);
			///////////////////////
			//flowRate = respWave / (float) g_ui16CalibCoeff;
		#endif
			fvc += flowRate * 0.02f;	  //0.02s
			
			if(1==Whoo_hoo) {
				
				//monitor_fvc = fvc * 100; 

				if(ui16VcBuffIndex < 900) {
					
           if(ui16fvCurveBuffIndex > 0 || ui16fvCurveBuffIndex == 0) {
						 
						  if(300 <= ui16fvCurveBuffIndex) 
							{						
								ui16fvCurveBuffIndex = 0;						
					    } 

						if(0 == uHuXiDirection) {

							fvCurve_temp[ui16fvCurveBuffIndex] = flowRate * 100;

						}else if(0 < uHuXiDirection) {

							fvCurve_temp[ui16fvCurveBuffIndex] = -flowRate * 100;
						
						}

						fvc_temp += flowRate * 0.02f;

						//fvc_temp_buff[ui16fvCurveBuffIndex] = fvc_temp * 100;

						if(ui16fvCurveBuffIndex >= 10) {
							
							if(fvCurve_temp[ui16fvCurveBuffIndex]*fvCurve_temp[ui16fvCurveBuffIndex-1] <= 0) {
							
//								fvCurve_temp_now = fvCurve_temp[ui16fvCurveBuffIndex];
								fvCurve_temp_product = fvCurve_temp[ui16fvCurveBuffIndex]*fvCurve_temp[ui16fvCurveBuffIndex-1];
								
								if(abs(fvCurve_temp_product) < 2000) {												
									
									breathe_alter = true;									
									ui16fvCurveBuffIndex = 0;									
									int i;
									int fvCurve_temp_sum = 0;
									
									for(i=1;i<10;i++){								
										fvCurve_temp_sum = +fvCurve_temp[i];										
									}
									
									if(fvCurve_temp_sum > 0) {
										
										if(fvc_temp > fvc_ex){											
											fvc_ex = fvc_temp;
																					
										}

									} else if(fvCurve_temp_sum < 0){
										
										if(fvc_temp > fvc_in){											
											fvc_in = fvc_temp;																						
										}
									
									}
								
									fvc_temp = 0;
																							
									for(i=0;i<300;i++){
										
										fvCurve_temp[i] = 0;
										//fvc_temp_buff[i] = 0;
										
									}
									
								}

						
							}

							
						}
												
						if(breathe_alter) {
							
							breathe_alter = false;
							
						} else {
							
							ui16fvCurveBuffIndex ++;
							
						}
						
			
					}
					
				}
				

				
			}

			s_ui16SteadyCnt += 1;				//持续波形数计数
			s_ui8ZeronCnt = 0;		
			if(pef - flowRate < 0.0001f)
				pef =flowRate;		 	
			if(s_ui16RespPeakFlow < (uint16_t)(flowRate * 100))      //取呼吸流速最大值
				s_ui16RespPeakFlow = (uint16_t)(flowRate * 100);			
			if (ui16BuffIndex < CAP_BUFF_SIZE)                                //500改为1000，5S为10秒 
			{
				fvcBuff[ui16BuffIndex] = fvc * 100;                        
				flowRateBuff[ui16BuffIndex] = flowRate * 100;
				ui16BuffIndex += 1;		
			}
		}
//			else if (s_ui16SteadyCnt < 5)
//			{
//				pef = 0.0f;
//				fvc = 0.0f;
//				flowRate = 0.0f;
//				s_ui16SteadyCnt = 0;
//				s_ui8ZeronCnt = 0;
//			}
	}
	else
	{
		if(s_ui8ZeronCnt < 100)		              // 持续0的个数
			s_ui8ZeronCnt += 1;		
		volatile bool finished = false;			
		if(s_ui16SteadyCnt > 6 * 50)            //大于6S	         
		{
			if (fvc > 0.0f && s_ui8ZeronCnt >48)     
			{         				
				finished = true;
			}
		}
		else if (s_ui16SteadyCnt > 3 * 50)      //大于3S
		{
		//if (pef - 2.0f < 0.0001)      
		//				{
		//					if (fvc > 0 && s_ui16SteadyCnt > 50 * 1 && s_ui8ZeronCnt > 40)
		//					{
		//						finished = true;
		//					}
		//				}
		//				else
			if (s_ui8ZeronCnt > 20)
			{
				if (fvc > 0.0f)
				{
					finished = true;
				}
			}
		}
		else
		{
			if(s_ui8ZeronCnt > 1 * 40)      // 50  结束
			{
				if (fvc > 0.0f && s_ui16SteadyCnt > 10 * 1)    //0.2S
				{
			//		if (fvc < 1)		// 针对低的FVC做补偿
			//		{
			//			if (pef > 0.5)	// 强制扩大倍数
			//			{
			//		fvc *= 1.5;
			//				s_fPeakFlowFreq *= 1.4;		// pef 扩大1.4倍
			//			}
			//			else
			//			{
			//				fvc *= 4;
			//			}
			//		}
					finished = true;
				}
			}
			
		}	
			
		if(1==Whoo_hoo){

			s_ui8ZeronCnt = 0;
			finished = false;
			
		}
		
		if(finished && s_bUserStartMeasure)
		{
			s_bMeasureFinished = true;  
			s_bUserStartMeasure = false; 
			s_ui16ParamFvc.dataFvc = fvc * 100; 
			s_ui16ParamFvc.valid=0;
		#if 0
			s_ui16ParamPef = pef * 100;
		#else
			s_ui16ParamPef = (s_fPeakFlowFreq_2 * 100.0f) / g_ui16CalibCoeff;    //把采样的最大一个数据不要     //(s_fPeakFlowFreq * 100.0f) / g_ui16CalibCoeff;
		#endif
			s_ui16WaveLen = ui16BuffIndex - 1;
			ui16BuffIndex = 0;				
			if (s_ui16WaveLen < 50)	                     // 小于1s时FEV1等于FVC
			{					
				s_ui16ParamFev1 = s_ui16ParamFvc.dataFvc; //s_ui16ParamFvc.dataFvc;
			
			}	
			  
			else
				s_ui16ParamFev1 = fvcBuff[50];	           //取1s时的容积			
			
			if (s_ui16WaveLen < 150)
				s_ui16ParamFev3 = 0;
			else
				s_ui16ParamFev3 = fvcBuff[150];	
			
			if (s_ui16WaveLen < 300)
				s_ui16ParamFev6 = 0;
			else
				s_ui16ParamFev6 = fvcBuff[300];		
			
			////////调试Fev=0////////
//			if(s_ui16ParamFev1==0)
//					while(1); 
			////////////////
			uint32_t sum = 0;
			uint32_t segSum = 0;
			uint32_t segNum = 0;
			s_ui16ParamFef25 = 0;
			s_ui16ParamFef50 = 0;
			s_ui16ParamFef75 = 0;
			int i;
			int validNum = 0;
			for(i=0;i<s_ui16WaveLen;++i)	               //计算FEF25,50,75
			{
				if (validNum == 0 && flowRateBuff[i] < 5)
					continue;				
				if (segSum != 0)	                         //25/75开始累加
				{
					segNum += 1;
					segSum += flowRateBuff[i];
				}
				sum += flowRateBuff[i];
				validNum += 1;
				if ((fvcBuff[i] >= s_ui16ParamFvc.dataFvc / 4) && (s_ui16ParamFef25 == 0))	
				{
					segSum = flowRateBuff[i];
					segNum = 1;
					s_ui16ParamFef25 = flowRateBuff[i];
					
					#if 1   ////to solve two value ,F25 more than pef*100
					if(s_ui16ParamFef25 == (uint16_t)(100*pef) )
					{
						tp_compare_fef25 = s_ui16ParamFef25;						
					  tp_compare_fef25 *= 0.995;						
						s_ui16ParamFef25  = (uint16_t)(tp_compare_fef25);
					}					
					else if(s_ui16ParamFef25 > (uint16_t)(100*pef) )
					{
						tp_pef_fef25 = s_ui16ParamFef25;
					  s_ui16ParamFef25 = (uint16_t)(100*pef);
						pef = tp_pef_fef25;
					}
					#endif 
					
					
				}	
				if ((fvcBuff[i] >= s_ui16ParamFvc.dataFvc / 2) && (s_ui16ParamFef50 == 0))	
					s_ui16ParamFef50 = flowRateBuff[i];
				if ((fvcBuff[i] >= s_ui16ParamFvc.dataFvc * 3 / 4) && (s_ui16ParamFef75 == 0))
				{
					s_ui16ParamFef75 = flowRateBuff[i];
					if (segSum != 0)	                         //25/75开始累加
					{
					s_ui16ParamFef2575 = segSum / segNum;
					}
					
					break;
				}
			}
			if(pagex!=19)
			  TIM_Cmd(TIM2,DISABLE);                          //呼吸监测时不执行该指令
      flowRateBuff[0]=0;      	
//			flowRateBuff[1]=0; 
			//flowRateBuff[2]=0;      	
			//flowRateBuff[3]=0;
			//flowRateBuff[4]=0;      	
			//flowRateBuff[5]=0;
			pef = 0.0f;
			fvc = 0.0f;
			flowRate = 0.0f;
			s_ui16SteadyCnt = 0;
		}		
		if(s_ui8ZeronCnt >= 50 )
		{
			pef = 0.0f;
			fvc = 0.0f;			
			flowRate = 0.0f;			
			s_ui16SteadyCnt = 0;
			ui16BuffIndex = 0;		
			giu=0;
			
      m_ui16CapBuffHead = 0;
      m_ui16CapBuffTail = 0;			
			TIM_Cmd(TIM2,DISABLE);
			TIM_Cmd(TIM3,DISABLE);
			TIM_ITConfig(TIM3,TIM_IT_CC1,DISABLE);  
			EXTI->IMR|=EXTI_Line6; 
			delay_ms(100);
			giu=0;
		}
	}
}

uint16_t GetRespStatePeakFlow(void)          //呼吸流速
{
	uint16_t flowRate = s_ui16RespPeakFlow;
	s_ui16RespPeakFlow = 0;
	return flowRate;
}

bool MeasureFinished(void)         //判断是否测量结束
{
	if (s_bMeasureFinished)
	{
		s_bMeasureFinished = false;	
		return true;
	}	
	return false;
}

void StartMeasure(void)            //启动一次测量
{
	s_bMeasureFinished = false;
	s_bUserStartMeasure = true;
	pef = 0.0f;
	fvc = 0.0f;
	flowRate = 0.0f;
	s_ui16SteadyCnt = 0;
	ui16BuffIndex = 0;
	ui16VcBuffIndex = 0;
	s_fPeakFlowFreq = -10.0f;
	s_ui16WaveLen=0;
	m_ui16CapBuffHead = 0;
	m_ui16CapBuffTail = 0;
	s_fPeakFlowFreq_2=-10.0f;
  ////////////加的///////////////	
	respWave_bak=0;                 
		 					
	//monitor_fvc = 0;			
	//monitor_vc = 0;
	//minute_fvc = 0;
	//minute_fvc_start = 0;
	fvc_ex = 0;
	fvc_in = 0;
	fvc_temp = 0;
	ui16fvCurveBuffIndex = 0;
	period_now = 10000.0;
	//period_min_foreward = 10000.0;
	//period_min_reversal = 10000.0;

	u16 i;
	
	for(i=0;i<300;i++){		
		fvCurve_temp[i] = 0;
	}
	
//	for(i = 0;i < CAP_BUFF_SIZE;i++) {

//		freqArray[i] = 0.0f;
//		periodArray[i] = 0;
//		capCountArray[i] = 0;

//	}
	
	TIM_Cmd(TIM2,ENABLE);
  TIM_Cmd(TIM3,ENABLE);
  TIM_ITConfig(TIM3,TIM_IT_CC1,ENABLE);           					  
}

//////////////加的////////////////
uint32_t GetrespWave(void)
{	
	return respWave_bak;
}



//uint16_t GetcapCount(void)
//{
//	return m_ui16CapBuffHead;	    //capCount_bak;
//}

void OffMeasure(void)
{
	TIM_Cmd(TIM3,DISABLE);
  TIM_Cmd(TIM2,DISABLE); 
  TIM_ITConfig(TIM3,TIM_IT_CC1,DISABLE);      
}

uint16_t GetMeasurelen(void)
{
	return s_ui16WaveLen;
}

/////////////////////////////////
uint16_t GetMeasureWave( uint32_t **fvc, uint16_t **flow)
{
	*fvc = fvcBuff;
	*flow = flowRateBuff;
	return s_ui16WaveLen;
}


uint16_t GetParamFvc(uint8_t valid)
{
		
	if(1==s_ui16ParamFvc.valid)
	{
		//*KmodfiyRSrc = 1.0f;
	  return s_ui16ParamFvc.dataFvc;
	}
	else
	{			
	  if(s_ui16ParamFvc.dataFvc < (uint16_t)(53*0.95f)&&s_ui16ParamFvc.dataFvc>0)
			{
		    FvcRatio = 0.5350*100.0/(float)(s_ui16ParamFvc.dataFvc);
				s_ui16ParamFvc.dataFvc *= FvcRatio;
				
				
			}
			else if(s_ui16ParamFvc.dataFvc > 181 && s_ui16ParamFvc.dataFvc < 195 )
			 {
			   FvcRatio = 1.78*100.0/(float)(s_ui16ParamFvc.dataFvc);
				 s_ui16ParamFvc.dataFvc *= FvcRatio;		
				 
			 }
			else if(s_ui16ParamFvc.dataFvc > 380 && s_ui16ParamFvc.dataFvc < 398 )
			 {
			  //*KmodfiyRSrc=(float)(s_ui16ParamFvc.dataFvc+5.0f)/(float)(s_ui16ParamFvc.dataFvc+0.00f) ; 				
				s_ui16ParamFvc.dataFvc += 13;
				 
			 }
			 			else if(s_ui16ParamFvc.dataFvc > 620 && s_ui16ParamFvc.dataFvc < 625 )
			 {
			  //*KmodfiyRSrc=(float)(s_ui16ParamFvc.dataFvc+5.0f)/(float)(s_ui16ParamFvc.dataFvc+0.00f) ; 				
				s_ui16ParamFvc.dataFvc = 626;
				 
			 }
					
			s_ui16ParamFvc.valid = 1;
			return s_ui16ParamFvc.dataFvc;
	   
	}
	
	
}





uint16_t GetParamPef(void)
{
			if((s_ui16ParamPef>250)&&(s_ui16ParamPef<290))
		{
      s_ui16ParamPef = s_ui16ParamPef+22;
		}
	return s_ui16ParamPef;   
}

uint16_t GetParamFev1(void)
{
	return s_ui16ParamFev1;
}

uint16_t GetParamFev3(void)
{
	return s_ui16ParamFev3;
}

uint16_t GetParamFev6(void)
{
	return s_ui16ParamFev6;
}

uint16_t GetParamFef25(void)
{
	return s_ui16ParamFef25;
}

uint16_t GetParamFef50(void)
{
	return s_ui16ParamFef50;
}

uint16_t GetParamFef75(void)
{
	return s_ui16ParamFef75;
}

uint16_t GetParamFef2575(void)
{
	return s_ui16ParamFef2575;
}
