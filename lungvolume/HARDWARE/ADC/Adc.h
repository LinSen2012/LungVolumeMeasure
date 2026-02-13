#ifndef _ADC_H
#define _ADC_H
#include "sys.h"

void Adc_Init(void);
void Adc_DMA_Init(void);	

void Battery_pic_inital(void);
void Battery_pic(void);
float Battery_adc(void);

#endif
