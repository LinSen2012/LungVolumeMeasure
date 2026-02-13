#include "stm32f10x.h"
#include "Adc.h"
#include "delay.h"
#include "sys.h"  
#include "usart.h"
#include "key.h"  
#include "wkup.h"

extern u8 Charging;

volatile u16 ADCConvertedValue[2];                       //用来存放ADC转换结果，也是DMA的目标地址,2通道，每通道采集10次后面取平均数

void Adc_Init(void)  
{ 	
	ADC_InitTypeDef ADC_InitStructure; 
	GPIO_InitTypeDef GPIO_InitStructure;
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA|RCC_APB2Periph_ADC1,ENABLE);	  //使能ADC1通道时钟
	ADC_DeInit(ADC1);                                       //复位，将ADC1相关的寄存器设为默认值
	RCC_ADCCLKConfig(RCC_PCLK2_Div8);                       //设置ADC分频因子6,72M/6=12,ADC最大时间不能超过14M 
	//PA1 作为模拟通道输入引脚                               
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_1;               //GPIO_Pin_1; //通道1=电池采样
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN;		        //模拟输入引脚
	GPIO_Init(GPIOA,&GPIO_InitStructure);	 
	ADC_DeInit(ADC1);                                       //复位ADC1,将外设 ADC1 的全部寄存器重设为缺省值
	ADC_InitStructure.ADC_Mode= ADC_Mode_Independent;	      //ADC工作模式:ADC1和ADC2工作在独立模式
	ADC_InitStructure.ADC_ScanConvMode = ENABLE;            //DISABLE;   //模数转换工作在非扫描模式  
	ADC_InitStructure.ADC_ContinuousConvMode = ENABLE;      //模数转换工作在连续转换模式
	ADC_InitStructure.ADC_ExternalTrigConv=ADC_ExternalTrigConv_None;	//转换由软件而不是外部触发启动
	ADC_InitStructure.ADC_DataAlign = ADC_DataAlign_Right;	//ADC数据右对齐
	ADC_InitStructure.ADC_NbrOfChannel = 2;	                //顺序进行规则转换的ADC通道的数目
	ADC_Init(ADC1, &ADC_InitStructure);	                    //根据ADC_InitStruct中指定的参数初始化外设ADCx的寄存器   
	ADC_TempSensorVrefintCmd(ENABLE);                       //打开内部温度和内部电压的DAM转换通道 
	ADC_RegularChannelConfig(ADC1,ADC_Channel_1, 1, ADC_SampleTime_239Cycles5);     //通道一转换结果保存到ADCConvertedValue[0~9][0]
	ADC_RegularChannelConfig(ADC1,ADC_Channel_17,2, ADC_SampleTime_239Cycles5);     //通道一转换结果保存到ADCConvertedValue[0~9][0]
	//ADC_RegularChannelConfig(ADC1, ADC_Channel_5, 3, ADC_SampleTime_239Cycles5);   //通道二转换结果保存到ADCConvertedValue[0~9][1] 
	//ADC_RegularChannelConfig(ADC1, ADC_Channel_6, 3, ADC_SampleTime_239Cycles5);
	//ADC_RegularChannelConfig(ADC1, ADC_Channel_7, 4, ADC_SampleTime_239Cycles5);
	ADC_DMACmd(ADC1,ENABLE);                                //开启ADC的DMA支持（要实现DMA功能，还需独立配置DMA通道等参数）
	ADC_Cmd(ADC1,ENABLE);	                                  //使能指定的ADC1
	ADC_ResetCalibration(ADC1);	                            //使能复位校准  	 
	while(ADC_GetResetCalibrationStatus(ADC1));	            //等待复位校准结束
	ADC_StartCalibration(ADC1);	                            //开启AD校准 
	while(ADC_GetCalibrationStatus(ADC1));		              //等待校准结束 
	ADC_SoftwareStartConvCmd(ADC1,ENABLE);		            //使能指定的ADC1的软件转换启动功能,需时在启动  
}


//*************************************
// 函数名称：DMA_Config_ADC1
// 函数功能：DMA 初始化配置
// 入口参数：无
// 出口参数：无
// 返 回 值：无
//***************************************/
void Adc_DMA_Init(void)	
{
  DMA_InitTypeDef DMA_InitStructure;
  RCC_AHBPeriphClockCmd(RCC_AHBPeriph_DMA1,ENABLE);                   //时钟开启_DMA1     
	DMA_InitStructure.DMA_PeripheralBaseAddr=(uint32_t)&(ADC1->DR);     //设置DMA外设地址
	DMA_InitStructure.DMA_MemoryBaseAddr =(uint32_t)&ADCConvertedValue; //设置DMA内存地址 
	DMA_InitStructure.DMA_DIR = DMA_DIR_PeripheralSRC;                  //DMA数据传输方向=外设到内存单向传输 
	DMA_InitStructure.DMA_BufferSize = 2;                               //缓存大小:一次大循环要传的数据大小,也是ADCConvertedValue
	DMA_InitStructure.DMA_PeripheralInc = DMA_PeripheralInc_Disable;    //DMA外设地址-不扩增
	DMA_InitStructure.DMA_MemoryInc = DMA_MemoryInc_Enable;             //DMA内存地址-扩增 
  DMA_InitStructure.DMA_PeripheralDataSize=DMA_PeripheralDataSize_HalfWord; //定义外设数据宽度为16位,fjkkaSize_Word; //DMA的外设数据的大小格式-- 1个字 32位 
	DMA_InitStructure.DMA_MemoryDataSize = DMA_MemoryDataSize_HalfWord; //DMA的外设数据的大小格式-- 半个字 16位
	DMA_InitStructure.DMA_Mode = DMA_Mode_Circular;                     //工作在循环缓存模式,DMA的读取次数，一个周期就结束（无循环）javascript:;javascript:;
  DMA_InitStructure.DMA_Priority = DMA_Priority_Medium;               //DMA的优先级-中等
  DMA_InitStructure.DMA_M2M = DMA_M2M_Disable;                        //DMA的内存到内存传输-关闭
	DMA_Init(DMA1_Channel1, &DMA_InitStructure);	                      //初始化指定通道
	DMA_Cmd(DMA1_Channel1,ENABLE);                                      //启动DMA通道一。
}	




////////////////////////////////
// 跟据锂电池电压调用图标显示    
////////////////////////////////
 
float Battery_adc(void)    
{ 	
  float adc_Value=2.42*ADCConvertedValue[0];
	return adc_Value;  	  
}	

                                           //电池图标;			
void Battery_pic_inital(void)    
{
	static uint8_t i;
	float adc_Value; 	
	float percent = 0.0;
	char iPerCent=0; 
	char BatStr[9]="j0.val=00";
	{ 
    adc_Value=Battery_adc(); 	   
		percent = (adc_Value-3.0)*1.0/1.2;
		iPerCent = (char)(percent*100);	
		if(adc_Value>3.0f) {
		if(iPerCent>99)
		{
		  iPerCent=99;
		}
		BatStr[7]='0'+iPerCent/10;
		BatStr[8]='0'+iPerCent-10*(iPerCent/10);
		USART3_Send_Text(BatStr);
		Tjc_End();
		if((iPerCent<50)&&(iPerCent>=10))
		{
			USART3_Send_Text(BatStr);
			Tjc_End();
		  USART3_Send_Text("j0.pco=");		               
			Tjc_data5(64512);
		}
		else if(iPerCent<10)
		{
			USART3_Send_Text(BatStr);
			Tjc_End();
		  USART3_Send_Text("j0.pco=");
			Tjc_data5(63488);
		}
	}

    if(adc_Value<=3.0f)                                           //电池低于3.0V屏灭
    {
			USART3_Send_Text("j0.val=0");	
			Tjc_End();
			++i;
			if(i>2)
			{				
        USART3_Send_Text("page 请充电");
				Tjc_End();				
        i=0;
        delay_ms(1000);				
				Sys_Enter_Standby();		
      }				
    }			
	}	
}

void Battery_pic(void)    
{	
	static uint8_t i;
	float adc_Value;
	float percent = 0.0;
	char iPerCent=0; 
	char BatStr[9]="j0.val=00";
	
	if(!Charging)                                                    //不充电显示
	{  
    adc_Value=Battery_adc(); 	   
		percent = (adc_Value-3.0)*1.0/1.2;
		iPerCent = (char)(percent*100);
		if(adc_Value>3.0f) {
		if(iPerCent>99)
		{
		  iPerCent=99;
		}
		BatStr[7]='0'+iPerCent/10;
		BatStr[8]='0'+iPerCent-10*(iPerCent/10);

			USART3_Send_Text(BatStr);
			Tjc_End();					
		if((iPerCent<50)&&(iPerCent>=10))
		{
			USART3_Send_Text(BatStr);
			Tjc_End();
		  USART3_Send_Text("j0.pco=");
			Tjc_data5(64512);
		}
		else if(iPerCent<10)
		{
			USART3_Send_Text(BatStr);
			Tjc_End();
		  USART3_Send_Text("j0.pco=");		               
			Tjc_data5(63488);
		}

	}
		}else if(adc_Value<=3.0f)                                           //电池低于3.0V屏灭                
    {
			USART3_Send_Text("j0.val=0");	
			Tjc_End();
			++i;
			if(i>2)
			{				
        USART3_Send_Text("page 请充电");
				Tjc_End();				
        i=0;
        delay_ms(1000);				
				Sys_Enter_Standby();		
      }				
    }			
}

