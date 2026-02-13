#ifndef _KEY_H
#define _KEY_H
#include "sys.h"
////////定义位变量/////////

//#define 	addrNewBit0 (((WEI*) & addrNewCode)->b0)           
//#define 	addrNewBit1 (((WEI*) & addrNewCode)->b1)
//#define 	addrNewBit2 (((WEI*) & addrNewCode)->b2)

#define KEY2 PBin(5)  
#define KEY3 PBin(4)
#define KEY4 PBin(3)

#define SOUNDS PAout(11)           //蜂鸣器开关,高电平供电，低电平断电 
#define MLT_05 PBout(6)            //蓝牙供电开关,低电平供电
#define PS3120A PAout(12)          //5V稳压控制位，
#define MLT_connection PAin(8)     //蓝牙连接检测,高电平已连接                   
#define P_N PBin(0)                //涡轮正反转判断，低电平正转，高电平反转   
//#define P_N PAin(7)              //涡轮正反转判断，低电平正转，高电平反转  
#define Switching2 PBout(1)        //涡轮信号内部/外部输入控制位2 
#define Switching1 PBout(2)        //涡轮信号内部/外部输入控制位1  
#define YJ33 PBout(8)              //3.3V电源控制端 
#define Q4_CON PAout(4)            //  
#define LED3 PAout(5)              // 

#define SwitchOpt(x)  do{if(x==1){Switching1=1;Switching2=1;}else{Switching1=0;Switching2=0;}}while(0)

void key_Init(void);
void KEY_Scan(void);
void KEY_up(void);
void KEY_Down(void);
void KEY_ok(void); 
void Tjc_str_xxx(char *text,uint16_t value);
void Tjc_Serial_number(u8 i);          //    
void Tjc_data5(u16 data);
void Tjc_data4_withoutEnd(u16 data);
void Tjc_data4(u16 data); 
void Check_Records(u16 Record_number);
void P_value(u8 Serial);
void Ce_data(u8 Serial);
void EXIC_B7Init(void);  

void Q4ConWacth(uint8_t i,char val);
void Tjc_ShowFamat_str_0_xx(char *text,uint16_t value);
void Tjc_ShowFamat_str_xx(char *text,uint16_t value);
#endif
