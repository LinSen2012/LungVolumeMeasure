#ifndef _SAMPLE_H_
#define _SAMPLE_H_

#include <stdbool.h>
#include <stdint.h>


struct strcutParamFvc
{
   uint16_t dataFvc;
	 uint8_t  valid;
};

static void TimerInvoke(void);
void InitCapture(void);				// 初始化捕获
void StartMeasure(void);			// 启动一次测量
bool MeasureFinished(void);		// 判断是否测量结束
//void TimerInvoke(void);				// 20ms调用一次

uint16_t GetParamFvc(uint8_t valid);		  // 获得参数FVC


//float GetMonitorPeriod(void);
uint16_t GetParamPef(void);		  // 获得参数PEF
uint16_t GetParamFev1(void);    // 获得参数FEF1
uint16_t GetParamFev3(void);    // 获得参数FEF3
uint16_t GetParamFev6(void);    // 获得参数FEF6
uint16_t GetParamFef25(void);   // 获得参数FEF25
uint16_t GetParamFef50(void);   // 获得参数FEF50 
uint16_t GetParamFef75(void);   // 获得参数FEF75
uint16_t GetParamFef2575(void); // 获得参数FEF2575
uint16_t GetMeasureWave(uint32_t **fvc, uint16_t **flow);	// 获取fvc曲线、流速曲线，返回值为当前曲线的长度

uint16_t GetRespStatePeakFlow(void);
void OffMeasure(void);
//uint16_t GetcapCount(void);     //转数
//uint32_t Getrespfreq(void);     //最大频
uint32_t GetrespWave(void);
uint16_t GetMeasurelen(void);
#endif
