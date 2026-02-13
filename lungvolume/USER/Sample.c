#include "Sample.h"
#include "stm32f10x_rcc.h"
#include "stm32f10x_tim.h"

static void InitTimer2(void)	// 产生20ms定时
{
	 TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
	 NVIC_InitTypeDef NVIC_InitStructure;
	 RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);
	 TIM_DeInit(TIM2);   
	 TIM_TimeBaseStructure.TIM_Period = 200 - 1;                             //重装载值    
	 TIM_TimeBaseStructure.TIM_Prescaler = 7200 - 1;                          //预分频值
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

//////////////延时2分自动进入待机状态///////////////
//Automatic_shutdown工作时清零,如果在一定时间内不清零,就进入
//低功耗摸式。
////////////////////////////////////////////////////

static void TimerInvoke(void);
void TIM2_IRQHandler(void)
{
  if(TIM_GetITStatus(TIM2, TIM_IT_Update)!= RESET)
  {
		__disable_irq;
		TimerInvoke();
		__enable_irq;
  }
  TIM_ClearITPendingBit(TIM2,TIM_FLAG_Update);
}

void InitCapture(void)
{
	TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructure; //????�???????????????????????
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
	
	NVIC_InitStructure.NVIC_IRQChannel = TIM3_IRQn;			  //??? TIM3 ????�???
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0; //????????? 0
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;		  //????????? 1
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;			  //???
	NVIC_Init(&NVIC_InitStructure);
	
	TIM_Cmd(TIM3, ENABLE);						//???TIMx ???
	
	TIM_ITConfig(TIM3, TIM_IT_Update, ENABLE); // TIM3????????????
	TIM_ITConfig(TIM3, TIM_IT_CC1, ENABLE);	//????????????
	
	InitTimer2();
}

static const uint16_t CAP_BUFF_SIZE = 128;
static uint32_t m_ui32aPeriodBuff[CAP_BUFF_SIZE];
static uint16_t m_ui16CapBuffHead = 0;
static uint16_t m_ui16CapBuffTail = 0;

void TIM3_IRQHandler(void)
{
	if (TIM_GetITStatus(TIM3, TIM_IT_CC1))			// ??????
	{
		m_ui32aPeriodBuff[m_ui16CapBuffHead] = TIM_GetCapture1(TIM3);
		m_ui16CapBuffHead += 1;                 
		if (m_ui16CapBuffHead >= CAP_BUFF_SIZE)
			m_ui16CapBuffHead = 0;
		
		TIM_ClearITPendingBit(TIM3,TIM_IT_CC1);
		TIM_SetCounter(TIM3,0);
	}
	else if (TIM_GetITStatus(TIM3, TIM_IT_Update))	// ??? 
	{
		TIM_ClearITPendingBit(TIM3,TIM_IT_Update);
	}
}

typedef struct
{
	float vol;
	uint16_t freq;
}CalibDataItem;

static const CalibDataItem CALB_DATA[] = {
	10,6700,
	9,6000,
	8,5840,
	7,4950,
	6,4500,
	5,3493,
	4,2600,
	2,1394,
	1,680,			// 680
	0.5,319
};

static uint32_t fvcBuff[50 * 10];
static uint16_t flowRateBuff[50 * 10];
static uint16_t s_ui16WaveLen;
static uint16_t ui16BuffIndex = 0;

static float fvc = 0.0f;
static float pef = 0.0f;
static bool s_bMeasureFinished = false;
static uint16_t s_ui16ParamFvc = 0;
static uint16_t s_ui16ParamPef = 0;

static void TimerInvoke(void)
{
	uint32_t respWave = 0;
	uint16_t capCount = 0;
	int16_t head = m_ui16CapBuffHead;
	if(head == m_ui16CapBuffTail)
	{
		respWave = 0;
		capCount = 0;
	}
	else
	{
		float freq = 0.0f;
		while (m_ui16CapBuffTail != head)
		{
			freq += 1000000.0f / m_ui32aPeriodBuff[m_ui16CapBuffTail];
			m_ui16CapBuffTail += 1;
			
			if (m_ui16CapBuffTail >= CAP_BUFF_SIZE)
				m_ui16CapBuffTail = 0;
			capCount += 1;
		}		
		freq /= capCount;
		respWave = freq;
	}
	
	static uint16_t s_ui16SteadyCnt = 0;
	static uint8_t s_ui8ZeronCnt = 0;

	float flowRate;

	// 3600 = 5L/s  2900 = 4L/s 1430 = 2L 690 = 1L
	if (respWave > 0)    
	{
		//if (GPIO_ReadInputDataBit(GPIOB,GPIO_Pin_0))
		{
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
				flowRate = respWave *CALB_DATA[8].vol / CALB_DATA[8].freq;		
			fvc += flowRate * 0.02;	         // 0.02s
			s_ui16SteadyCnt += 1;
			s_ui8ZeronCnt = 0;		
			if (pef - flowRate < 0.0001f)
				pef = flowRate;
			
			if (ui16BuffIndex < 500)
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
	else                                    //??  
	{
		if(s_ui8ZeronCnt < 100)               
			s_ui8ZeronCnt += 1;		
		volatile bool finished = false;			
		if (s_ui16SteadyCnt > 6 * 50)	// ???????????????????????
		{
			if (fvc > 0.0f && s_ui8ZeronCnt > 40)
			{
				finished = true;
			}
		}
		else if (s_ui16SteadyCnt > 3 * 50)
		{
			//if (pef - 2.0f < 0.0001) // ??�???????L??????????????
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
			if (s_ui8ZeronCnt > 5)
			{
				if (fvc > 0.0f && s_ui16SteadyCnt > 20 * 1)
				{
					finished = true;
				}
			}
		}
		
		if(finished)
		{
			s_bMeasureFinished = true;
			s_ui16ParamFvc = fvc * 100;
			s_ui16ParamPef = pef * 100;
			s_ui16WaveLen = ui16BuffIndex;
			ui16BuffIndex = 0;
		
			pef = 0.0f;
			fvc = 0.0f;
			flowRate = 0.0f;
			s_ui16SteadyCnt = 0;
		}			
		if (s_ui8ZeronCnt >= 80)
		{
			pef = 0.0f;
			fvc = 0.0f;
			flowRate = 0.0f;
			s_ui16SteadyCnt = 0;
			ui16BuffIndex = 0;
		}
	}
}

bool MeasureFinished(void)
{
	if (s_bMeasureFinished)
	{
		s_bMeasureFinished = false;
		return true;
	}
	return false;
}

uint16_t GetMeasureWave(const uint32_t **fvc,const uint16_t **flow)
{
	*fvc = fvcBuff;
	*flow = flowRateBuff;
	return s_ui16WaveLen;
}

uint16_t GetParamFvc(void)
{
	return s_ui16ParamFvc;
}

uint16_t GetParamPef(void)
{
	return s_ui16ParamPef;
}
