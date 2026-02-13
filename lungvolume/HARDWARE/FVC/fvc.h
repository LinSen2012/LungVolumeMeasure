#ifndef _FVC_H
#define _FVC_H
//#include "stm32f10x.h"
#include "sys.h" 

#define Time_base_05 200    
#define Time_base_10 100 
#define Time_base_20 50       
#define Time_base_40 25     //40mL    
#define Time_base_50 20     //50mL
//#define Address Serial_number_p*45-45   


/////////////////////////
void fvc_Changeover(void);
u16 g_Calculation_expected_value(u16 number,u8 pf);
void Send_data(u8 data,u8 h_x);

void Draw_line(u16 x1,u16 y1,u16 x2,u16 y2);

//void Draw_line_VT3a(u16 *fvcWaveh,u16 dataLen); 
//void Draw_line_VT3a(u16 *fvcWaveh,u16 dataLen); 
//void Draw_line_VT4a(u16 *fvcWaveh,u16 dataLen); 
//void Draw_line_VT5a(u16 *fvcWaveh,u16 dataLen); 
//void Draw_line_VT6a(u16 *fvcWaveh,u16 dataLen); 
//void Draw_line_VT7a(u16 *fvcWaveh,u16 dataLen); 
//void Draw_line_VT8a(u16 *fvcWaveh,u16 dataLen); 
//void Draw_line_VT10a(u16 *fvcWaveh,u16 dataLen); 
//void Draw_line_VT11a(u16 *fvcWaveh,u16 dataLen); 
//void Draw_line_VT12a(u16 *fvcWaveh,u16 dataLen); 
//void Draw_line_VT13a(u16 *fvcWaveh,u16 dataLen); 

//void Draw_line_FV3a(u16 *flowWave,u16 *fvcWave,u16 dataLen); 
//void Draw_line_FV4a(u16 *flowWave,u16 *fvcWave,u16 dataLen); 
//void Draw_line_FV5a(u16 *flowWave,u16 *fvcWave,u16 dataLen); 
//void Draw_line_FV6a(u16 *flowWave,u16 *fvcWave,u16 dataLen);
//void Draw_line_FV7a(u16 *flowWave,u16 *fvcWave,u16 dataLen); 
//void Draw_line_FV8a(u16 *flowWave,u16 *fvcWave,u16 dataLen); 
//void Draw_line_FV9a(u16 *flowWave,u16 *fvcWave,u16 dataLen); 
//void Draw_line_FV10a(u16 *flowWave,u16 *fvcWave,u16 dataLen);
//void Draw_line_FV11a(u16 *flowWave,u16 *fvcWave,u16 dataLen); 
//void Draw_line_FV12a(u16 *flowWave,u16 *fvcWave,u16 dataLen);
//void Draw_line_FV13a(u16 *flowWave,u16 *fvcWave,u16 dataLen);
uint16_t MaxValue(uint16_t data[],uint16_t size);

void EnLargeData(uint16_t data[],uint16_t size,float k);
int8_t CheckFlowWaveDownstair(uint16_t data[],uint16_t size,uint16_t JumpLimt);
void LowPassFilter(uint16_t input[],uint16_t size,float alpha);

#if 0
uint16_t MaxValueModify(uint16_t data[],uint16_t size,uint16_t des_max);
void FilterFlowWave(uint16_t data[],uint16_t size,uint16_t JumpLimt,uint8_t *filterfinish);
#endif

//void Draw_line_FVH(u16 *flowWave,u16 *fvcWave,u16 dataLen,u8 Pixels_x,u16 fvc_Total,u8 Pixels_y1,u16 flowWave_Total); 
//void Draw_line_VTH(u16 *fvcWave,u16 dataLen,u8 Pixels,u16 fvc_Total,float TIME_Than); 

void Draw_line_VT(u8 Pixels,u16 fvc_Total,float TIME_Than); 
void Draw_line_FV(u8 Pixels_x,u16 fvc_Total,u8 Pixels_y1,u16 flowWave_Total);

//void Draw_line_FV3(void);
//void Draw_line_VT3(void);
//void Draw_line_FV4(void);
//void Draw_line_VT4(void);
//void Draw_line_FV5(void);
//void Draw_line_VT5(void);
//void Draw_line_FV6(void);
//void Draw_line_VT6(void);
//void Draw_line_FV7(void);
//void Draw_line_VT7(void);
//void Draw_line_FV8(void);
//void Draw_line_VT8(void);
//void Draw_line_FV9(void);
////void Draw_line_VT9(u8 y,u8 t);
//void Draw_line_FV10(void);
//void Draw_line_VT10(void);
//void Draw_line_FV11(void);
//void Draw_line_VT11(void);
//void Draw_line_FV12(void);
//void Draw_line_VT12(void);
//void Draw_line_FV13(void);
//void Draw_line_VT13(void);


//void linearSmooth3 (u8 in[],u8 out[],u8 N);
///////
//u16 fev1_value1000(u8 data);
//u8 Fitting(u16 data); 
void a1234a(u16 *data);   //(u16 fv,u16 pe,u16 F1,u16 F25,u16 F50,u16 F75,u16 Fe2575);
u8* fvcflowWavetemp(u8 Choose);
#endif
