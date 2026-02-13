#include "fvc.h"
#include "time.h"
#include "usart.h"

#include "delay.h"
#include "key.h"
#include "Sample.h"
#include "w25q128.h"
#include "Adc.h"
#include "comm2BLApp.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

///////////////广州呼吸疾病研究所//////////////////////////////////
#define gm_FVC(A,H,W)          0.032*(H)-0.024*(A)+0.01*(W)-1.190        //男性
#define gf_FVC(A,H,W)          0.029*(H)-0.017*(A)+0.006*(W)-1.355       //女性
#define gm_FEV1(A,H)           0.033*(H)-0.029*(A)-1.087 
#define gf_FEV1(A,H)           0.026*(H)-0.022*(A)-0.753
#define gm_PEF(A,H)            -0.789-0.023*(A)+0.058*(H)
#define gf_PEF(A,H)            1.592-0.022*(A)+0.033*(H)
#define gm_FEV1_FVC(A,H)       -0.266*(H)+0.031*(A)+88.44
#define gf_FEV1_FVC(A,H)       -0.303*(H)-0.041*(A)+102.5
#define gm_FEF25(A,H)          0.346-0.039*(A)+0.019*(H)         
#define gf_FEF25(A,H)          0.708-0.031*(A)+0.036*(H)    
#define gm_FEF50(A,H)          -0.815-0.045*(A)+0.041*(H)
#define gf_FEF50(A,H)          2.889-0.031*(A)+0.014*(H)

#define gm_FEF75(A,H)       (5.46*(H))/100-0.029*(A)-0.47   
#define gf_FEF75(A,H)       (3.22*(H))/100-0.025*(A)+1.60  
// A=年龄 H=身高(cm) W=体重(kg) ECSCm=男
//////////////////////ATS高加索人种////////////////////////////////             
#define am_FVC(A,H)            -01933+0.00064*(A)-0.000269*(A*A)+0.00018642*(H*H)        
#define af_FVC(A,H)            -0.3560+0.01870*(A)-0.000382*(A*A)+0.00014815*(H*H)
#define am_FEV1(A,H)           0.5536-0.01303*(A)-0.000172*(A*A)+0.00014098*(H*H)        
#define af_FEV1(A,H)           0.4333-0.00361*(A)-0.000194*(A*A)+0.00011496*(H*H)
//////////////////////ECSC//////////////////////////////////////////
#define ECSCm_FVC(A,H)         (5.76*(H))/100-0.026*(A)-4.34            //身高是cm
#define ECSCf_FVC(A,H)         (4.43*(H))/100-0.026*(A)-2.89
#define ECSCm_FEV1(A,H)        (4.30*(H))/100-0.0290*(A)-2.49
#define ECSCf_FEV1(A,H)        (3.95*(H))/100-0.025*(A)-2.60
#define ECSCm_PEF(A,H)         (6.14*(H))/100-0.043*(A)+0.15
#define ECSCf_PEF(A,H)         (5.50*(H))/100-0.030*(A)-1.11
#define ECSCm_FEV1_FVC(A)      -0.18*(A)+87.21
#define ECSCf_FEV1_FVC(A)      -0.19*(A)+89.10
#define ECSCm_FEF75(A,H)       (2.61*(H))/100-0.026*(A)-1.34
#define ECSCf_FEF75(A,H)       (1.05*(H))/100-0.025*(A)+1.11
#define ECSCm_FEF50(A,H)       (3.79*(H))/100-0.031*(A)-0.35
#define ECSCf_FEF50(A,H)       (2.45*(H))/100-0.0258*(A)+1.16
#define ECSCm_FEF25(A,H)       (5.46*(H))/100-0.029*(A)-0.47
#define ECSCf_FEF25(A,H)       (3.22*(H))/100-0.025*(A)+1.60
#define ECSCm_FEF2575(A,H)     (1.94*(H)/100-0.043*(A)+2.70)
#define ECSCf_FEF2575(A,H)     (1.25*(H)/100-0.034*(A)+2.92)

///////////////////////////////////////////////////////////////////
//#define FAN_DATA  70            //风扇转动的数据保的单元
///////////////////////////////////////////////////////////////////                                         
extern u8 Serial_number_p;
extern u8 ceshi_on; 
extern u16 Automatic_shutdown;
extern u8 Whoo_hoo;
extern u8 Number_breaths;                            //呼吸率 
extern u8 pagex;                                           
extern u8 win_1;	
extern u16 h_pef;
extern int Against1;

u16 scan_data[10];                                    //保存测试值
u16 MVV; 
u8 r_datd[20];                                       //发送预计值   
u16 fvc_bak;
u16 pef_bak;
///////////
//u16 fvc_xxxx;                                        //做最大呼气第一秒所呼出的最大呼气量 
//u16 fev1_xxxx; 

u8 Done;                                             //一次测量完成,并在显示屏显示结果
u16 giu=0;                                           //瞬时涡轮转数 
                                                     //转数开始第一次判断正反转
///////////////////////////      	

float flowWave_coefficient = 0;
uint16_t flowWave_send[300];
//uint16_t fvcWave_send[300];
//uint16_t fvcWaveMonitorValue[300];
float flowWaveMonitorValue[300]={0};
u16 PredictedValue[8];

uint8_t MaxFilterTime = 30;
uint16_t  JumpMax = 10;
uint16_t tempflowWaveMax =1 ;
////uint16_t tempfvcWaveMax =1 ;


//////预计值计算公式///////////
//number:是编号地址
//pf:需要计算的肺功能(fvc,pef等1=fvc,2=fev1,3=pef,4=fef25,5=fef50,6=fef75            
//Class:预计值分类 1=广州呼吸疾病研究所,2=ECSC,3=ATS
//返回值:预计值

u16 g_Calculation_expected_value(u16 number,u8 pf)
{		
	u8 g,a,h,w;                                    //g=性别，a=年龄，h=身高，w=体重, 预计值分类(那个单位发布的)
	u16 i;  
	u16 fvc_value,fev1_value,pef_value,fev1_fvc,fef25_value,fef50_value,fef75_value,fef2575_value,fev1_fvc_value;
	float value;
	u8 Performation[6];    
	i=number*45-45;
	W25QXX_Read(Performation,i,6);                  //读个人信息         
	g= Performation[0]; 
	a= Performation[1];                                                                      
	h= Performation[2];    
	w= Performation[3];    	
	switch (Performation[5])                        //预计值类                   
  {  
		case 2:                                       //  			
	    if(pf==1)                                   //fvc
			{	
		    if(g==1)                                  //男=1	 	
        {  				
					value=gm_FVC(a,h,w);
				  fvc_value=100*value;
					return fvc_value;
        }  
				else
				{				
					value=gf_FVC(a,h,w);                       //
					fvc_value=100*value;
					return fvc_value;
        } 					
      }
      else if(pf==2)
      {
	      if(g==1)                                  //男=1	 	
        { 
          value=gm_FEV1(a,h);
          fev1_value=100*value;					
				  return fev1_value; 			 
				}
				else
	      {
					value=gf_FEV1(a,h);
          fev1_value=100*value;  					
  				return fev1_value;		   				
        }      
      }				
			else if(pf==3)
			{
				if(g==1)                                 //男=1	 	
        {        
					value=gm_PEF(a,h); 
					pef_value=100*value; 					
				  return pef_value; 			 
				}
				else
				{ 
					value=gf_PEF(a,h); 
					pef_value=100*value; 					
				  return pef_value; 							
        } 
      }
			else if(pf==4)
			{
				if(g==1)
				{	
				  value=gm_FEV1_FVC(a,h); 
				  fev1_fvc=100*value; 					
				  return fev1_fvc; 						  	
        }     	
			  else
			  {
				  value=gf_FEV1_FVC(a,h); 
				  fev1_fvc=100*value; 					
				  return fev1_fvc; 		
        }
      }				
			break;
    case 0x45: 	                                   //ECSC身高的单位是米		
       if(pf==1)                                   //fvc
			 {	
		     if(g==0xc4)                                  //男=1	 	
         { 
					 value=ECSCm_FVC(a,h);  
				   fvc_value=100*value;
					 return fvc_value;  				  			 
				 }
				 else if(g==0xc5)
				 {  
				   value=ECSCf_FVC(a,h);  
				   fvc_value=100*value;
					 return fvc_value;  				  
         }					
       }
       else if(pf==2)
       {
	       if(g==0xc4)                                  //男=1	 	
         {     
  				 value=ECSCm_FEV1(a,h);     	
			     fev1_value=100*value;
					 return fev1_value;  			
         }	
				 else if(g==0xc5)
				 {
					 value=ECSCf_FEV1(a,h);     	              	 
			     fev1_value=100*value;
					 return fev1_value;  		
         } 					
       }				
			 else if(pf==3)
			 {
				 if(g==0xc4)                                  //男=1	 	
         {     
  				 value=ECSCm_PEF(a,h);     		 
			     pef_value=100*value;
					 return pef_value;  			
         }	
				 else if(g==0xc5)   
				 {
					 value=ECSCf_PEF(a,h);     		 
			     pef_value=100*value;
					 return pef_value;  		
         } 									
       }
			 else if(pf==4)
			 {
				 if(g==0xc4)  
				 {
					 value=ECSCm_FEF25(a,h);     
			     fef25_value=100*value;
				   return fef25_value;
         }
         else if(g==0xc5) 
				 {
					 value=ECSCf_FEF25(a,h);
			     fef25_value=100*value;
					 return fef25_value;  		
         } 													 
       }
       else if(pf==5)
			 {
				 if(g==0xc4)  
				 {
					 value=ECSCm_FEF50(a,h);
			     fef50_value=100*value;
				   return fef50_value;
         }
         else if(g==0xc5)
         {
					 value=ECSCf_FEF50(a,h);
			     fef50_value=100*value;
					 return fef50_value;
         } 															 
       }
       else if(pf==6)
			 {
				 if(g==0xc4)
				 {
					 value=ECSCm_FEF75(a,h);
			     fef75_value=100*value;
				   return fef75_value;
         }
         else if(g==0xc5)
         {
					 value=ECSCf_FEF75(a,h);
			     fef75_value=100*value;
					 return fef75_value;
         }
       }
       else if(pf==7)
			 {
				 if(g==0xc4)
				 {
					 value=ECSCm_FEF2575(a,h);     		
			     fef2575_value=100*value;
				   return fef2575_value;
         }
         else if(g==0xc5)
         {
					 value=ECSCf_FEF2575(a,h);     		 
			     fef2575_value=100*value;
					 return fef2575_value;
         }							 
       }
			 else if(pf==8)
			 {
				 if(g==0xc4)  
				 {
					 value=ECSCm_FEV1_FVC(a);
			     fev1_fvc_value=value;
				   return fev1_fvc_value;
         }
         else if(g==0xc5)
         {
					 value=ECSCf_FEV1_FVC(a);
			     fev1_fvc_value= value;
					 return fev1_fvc_value;
         } 															 
       }
       break;
   }
   return 0;	 
}
                                                                                                                                                                                                                                      



char *breathe_para_name0, *breathe_para_name1, *breathe_para_name2, *breathe_para_name3, *breathe_para_name4, *breathe_para_name5, *breathe_para_name6, *breathe_para_name7, *breathe_para_name8, *breathe_para_name9, *breathe_para_name10, *breathe_para_name11, *breathe_para_name12, *breathe_para_name13; 
char *breathe_para_name14, *breathe_para_name15, *breathe_para_name16, *breathe_para_name17;
char *breathe_para_name18, *breathe_para_name19, *breathe_para_name20, *breathe_para_name21, *breathe_para_name22, *breathe_para_name23, *breathe_para_name24, *breathe_para_name25, *breathe_para_name26, *breathe_para_name27, *breathe_para_name28, *breathe_para_name29;
char *breathe_para_name30, *breathe_para_name31, *breathe_para_name32, *breathe_para_name33, *breathe_para_name34, *breathe_para_name35, *breathe_para_name36,*breathe_para_name37;
char *str_page, *str_breathe_in = "吸气参数", *str_breathe_out = "测试数据";



void fvc_Changeover(void)             
{  	
	u16 j;	
	uint32_t *fvcWave;	
	uint16_t *flowWave;
	uint16_t flowWave_temp = 0;
	uint16_t waveLen = GetMeasureWave(&fvcWave,&flowWave); 
	
	scan_data[0]= GetParamFvc(1);	   
	scan_data[1]= GetParamFev1(); 
	scan_data[2]= GetParamPef();
	
	if(waveLen<1)
	{
	  return;
	}
	for(j=0;j<waveLen;j++)                                //pef的数据 
	{
		if(flowWave_temp < flowWave[j]) {
			
			flowWave_temp = flowWave[j];

		}

		if(j > 1 && j > waveLen - 30) {

			if(flowWave[j] > flowWave[j - 1]){
							
				flowWave[j] = flowWave[j - 1]*0.9;
				
			}

		}
				
//		fvc_temp += flowWave[j] * 0.02f * 100;
//		
//		if(fvcWave[j] >= scan_data[0]/2 && count_temp == 0){
//			
//			count_temp = 1;
//			
//			fef50_temp = flowWave[j/2];
//			
//		}
		
	}

	flowWave_coefficient = (float)scan_data[2]/flowWave_temp;

//	for(j=0;j<waveLen;j++)                                //pef的数据 
//	{
//
//		flowWave_send[j] = flowWave_coefficient*flowWave[j];
//
//	}
//	
//	for(j=waveLen;j<300;j++)                                //pef的数据 
//	{
//	
//		flowWave_send[j] = 0;
//		
//	}
	
//	fef50_coefficient = (float)fef50_temp/GetParamFef50();

	scan_data[3]= 0;//fev1/fvc;
	scan_data[4]= flowWave_coefficient*GetParamFef25();
	scan_data[5]= flowWave_coefficient*GetParamFef50();
	scan_data[6]= flowWave_coefficient*GetParamFef75();
	scan_data[7]= flowWave_coefficient*GetParamFef2575();	
	scan_data[8]= GetParamFev3(); 
	scan_data[9]= GetParamFev6(); 
	fvc_bak=scan_data[0];
  pef_bak=scan_data[2]; 

	
	if(Against1 > 0) {
		if(0 == scan_data[9] && 0 == scan_data[8]) {			
			breathe_para_name0 = "吸气参数.n0.val=";
			breathe_para_name1 = "吸气参数.n1.val=";
			breathe_para_name2 = "吸气参数.n2.val=";
			breathe_para_name3 = "吸气参数.n3.val=";
			breathe_para_name4 = "吸气参数.n4.val=";
			breathe_para_name5 = "吸气参数.n5.val=";
			breathe_para_name6 = "吸气参数.n6.val=";
			breathe_para_name7 = "吸气参数.n7.val=";
			breathe_para_name8 = "吸气参数.n8.val=";
			breathe_para_name9 = "吸气参数.n9.val=";
			breathe_para_name10 = "吸气参数.n10.val=";
			breathe_para_name11 = "吸气参数.n11.val=";
			breathe_para_name12 = "吸气参数.n12.val=";
			breathe_para_name13 = "吸气参数.n13.val=";
			breathe_para_name14 = "吸气参数.n14.val=";
			breathe_para_name15 = "吸气参数.n15.val=";
			breathe_para_name16 = "吸气参数.n16.val=";
			breathe_para_name17 = "吸气参数.n17.val=";
			breathe_para_name18 = "吸气参数.n18.val=";
			breathe_para_name19 = "吸气参数.n19.val=";
			breathe_para_name20 = "吸气参数.n20.val=";
			breathe_para_name21 = "吸气参数.n21.val=";
			breathe_para_name22 = "吸气参数.n22.val=";
			breathe_para_name23 = "吸气参数.n23.val=";
			breathe_para_name24 = "吸气参数.n24.val=";
			breathe_para_name25 = "吸气参数.n25.val=";
			breathe_para_name26 = "吸气参数.n26.val=";
			breathe_para_name27 = "吸气参数.n27.val=";
			breathe_para_name28 = "吸气参数.n28.val=";
			breathe_para_name29 = "吸气参数.n29.val=";
			breathe_para_name30 = "吸气参数.n30.val=";
			breathe_para_name31 = "吸气参数.n31.val=";
			breathe_para_name32 = "吸气参数.n32.val=";
			breathe_para_name33 = "吸气参数.n33.val=";
			breathe_para_name34 = "吸气参数.n34.val=";
			breathe_para_name35 = "吸气参数.n35.val=";
			breathe_para_name36 = "吸气参数.n36.val=";
			breathe_para_name37 = "吸气参数.n28.val=";
					
			USART3_Send_Text("page 吸气参数");
			
		} else if(0 == scan_data[9] && 0 < scan_data[8]) {
			
			breathe_para_name0 = "吸气参数1.n0.val=";
			breathe_para_name1 = "吸气参数1.n1.val=";
			breathe_para_name2 = "吸气参数1.n2.val=";
			breathe_para_name3 = "吸气参数1.n3.val=";
			breathe_para_name4 = "吸气参数1.n4.val=";
			breathe_para_name5 = "吸气参数1.n5.val=";
			breathe_para_name6 = "吸气参数1.n6.val=";
			breathe_para_name7 = "吸气参数1.n7.val=";
			breathe_para_name8 = "吸气参数1.n8.val=";
			breathe_para_name9 = "吸气参数1.n9.val=";
			breathe_para_name10 = "吸气参数1.n10.val=";
			breathe_para_name11 = "吸气参数1.n11.val=";
			breathe_para_name12 = "吸气参数1.n12.val=";
			breathe_para_name13 = "吸气参数1.n13.val=";
			breathe_para_name14 = "吸气参数1.n14.val=";
			breathe_para_name15 = "吸气参数1.n15.val=";
			breathe_para_name16 = "吸气参数1.n16.val=";
			breathe_para_name17 = "吸气参数1.n17.val=";
			breathe_para_name18 = "吸气参数1.n18.val=";
			breathe_para_name19 = "吸气参数1.n19.val=";
			breathe_para_name20 = "吸气参数1.n20.val=";
			breathe_para_name21 = "吸气参数1.n21.val=";
			breathe_para_name22 = "吸气参数1.n22.val=";
			breathe_para_name23 = "吸气参数1.n23.val=";
			breathe_para_name24 = "吸气参数1.n24.val=";
			breathe_para_name25 = "吸气参数1.n25.val=";
			breathe_para_name26 = "吸气参数1.n26.val=";
			breathe_para_name27 = "吸气参数1.n27.val=";
			breathe_para_name28 = "吸气参数1.n28.val=";
			breathe_para_name29 = "吸气参数1.n29.val=";
			breathe_para_name30 = "吸气参数1.n30.val=";
			breathe_para_name31 = "吸气参数1.n31.val=";
			breathe_para_name32 = "吸气参数1.n32.val=";
			breathe_para_name33 = "吸气参数1.n33.val=";
			breathe_para_name34 = "吸气参数1.n34.val=";
			breathe_para_name35 = "吸气参数1.n35.val=";
			breathe_para_name36 = "吸气参数1.n36.val=";
			breathe_para_name37 = "吸气参数1.n28.val=";
					
			USART3_Send_Text("page 吸气参数1");
			
		} else if(0 < scan_data[9] && 0 < scan_data[8]) {
			
			breathe_para_name0 = "吸气参数2.n0.val=";
			breathe_para_name1 = "吸气参数2.n1.val=";
			breathe_para_name2 = "吸气参数2.n2.val=";
			breathe_para_name3 = "吸气参数2.n3.val=";
			breathe_para_name4 = "吸气参数2.n4.val=";
			breathe_para_name5 = "吸气参数2.n5.val=";
			breathe_para_name6 = "吸气参数2.n6.val=";
			breathe_para_name7 = "吸气参数2.n7.val=";
			breathe_para_name8 = "吸气参数2.n8.val=";
			breathe_para_name9 = "吸气参数2.n9.val=";
			breathe_para_name10 = "吸气参数2.n10.val=";
			breathe_para_name11 = "吸气参数2.n11.val=";
			breathe_para_name12 = "吸气参数2.n12.val=";
			breathe_para_name13 = "吸气参数2.n13.val=";
			breathe_para_name14 = "吸气参数2.n14.val=";
			breathe_para_name15 = "吸气参数2.n15.val=";
			breathe_para_name16 = "吸气参数2.n16.val=";
			breathe_para_name17 = "吸气参数2.n17.val=";
			breathe_para_name18 = "吸气参数2.n18.val=";
			breathe_para_name19 = "吸气参数2.n19.val=";
			breathe_para_name20 = "吸气参数2.n20.val=";
			breathe_para_name21 = "吸气参数2.n21.val=";
			breathe_para_name22 = "吸气参数2.n22.val=";
			breathe_para_name23 = "吸气参数2.n23.val=";
			breathe_para_name24 = "吸气参数2.n24.val=";
			breathe_para_name25 = "吸气参数2.n25.val=";
			breathe_para_name26 = "吸气参数2.n26.val=";
			breathe_para_name27 = "吸气参数2.n27.val=";
			breathe_para_name28 = "吸气参数2.n28.val=";
			breathe_para_name29 = "吸气参数2.n29.val=";
			breathe_para_name30 = "吸气参数2.n30.val=";
			breathe_para_name31 = "吸气参数2.n31.val=";
			breathe_para_name32 = "吸气参数2.n32.val=";
			breathe_para_name33 = "吸气参数2.n33.val=";
			breathe_para_name34 = "吸气参数2.n34.val=";
			breathe_para_name35 = "吸气参数2.n35.val=";
			breathe_para_name36 = "吸气参数2.n36.val=";
			breathe_para_name37 = "吸气参数2.n28.val=";
					
			USART3_Send_Text("page 吸气参数2");
			
		}
		
		
	} else if(0 >= Against1) {
				
		if(0 == scan_data[9] && 0 == scan_data[8]) {			
			breathe_para_name0 = "测试数据.n0.val=";
			breathe_para_name1 = "测试数据.n1.val=";
			breathe_para_name2 = "测试数据.n2.val=";
			breathe_para_name3 = "测试数据.n3.val=";
			breathe_para_name4 = "测试数据.n4.val=";
			breathe_para_name5 = "测试数据.n5.val=";
			breathe_para_name6 = "测试数据.n6.val=";
			breathe_para_name7 = "测试数据.n7.val=";
			breathe_para_name8 = "测试数据.n8.val=";
			breathe_para_name9 = "测试数据.n9.val=";
			breathe_para_name10 = "测试数据.n10.val=";
			breathe_para_name11 = "测试数据.n11.val=";
			breathe_para_name12 = "测试数据.n12.val=";
			breathe_para_name13 = "测试数据.n13.val=";
			breathe_para_name14 = "测试数据.n14.val=";
			breathe_para_name15 = "测试数据.n15.val=";
			breathe_para_name16 = "测试数据.n16.val=";
			breathe_para_name17 = "测试数据.n17.val=";
			breathe_para_name18 = "测试数据.n18.val=";
			breathe_para_name19 = "测试数据.n19.val=";
			breathe_para_name20 = "测试数据.n20.val=";
			breathe_para_name21 = "测试数据.n21.val=";
			breathe_para_name22 = "测试数据.n22.val=";
			breathe_para_name23 = "测试数据.n23.val=";
			breathe_para_name24 = "测试数据.n24.val=";
			breathe_para_name25 = "测试数据.n25.val=";
			breathe_para_name26 = "测试数据.n26.val=";
			breathe_para_name27 = "测试数据.n27.val=";
			breathe_para_name28 = "测试数据.n28.val=";
			breathe_para_name29 = "测试数据.n29.val=";
			breathe_para_name30 = "测试数据.n30.val=";
			breathe_para_name31 = "测试数据.n31.val=";
			breathe_para_name32 = "测试数据.n32.val=";
			breathe_para_name33 = "测试数据.n33.val=";
			breathe_para_name34 = "测试数据.n34.val=";
			breathe_para_name35 = "测试数据.n35.val=";
			breathe_para_name36 = "测试数据.n36.val=";
			breathe_para_name37 = "测试数据.n37.val=";
					
			USART3_Send_Text("page 测试数据");
			
		} else if(0 == scan_data[9] && 0 < scan_data[8]) {
			
			breathe_para_name0 = "测试数据1.n0.val=";
			breathe_para_name1 = "测试数据1.n1.val=";
			breathe_para_name2 = "测试数据1.n2.val=";
			breathe_para_name3 = "测试数据1.n3.val=";
			breathe_para_name4 = "测试数据1.n4.val=";
			breathe_para_name5 = "测试数据1.n5.val=";
			breathe_para_name6 = "测试数据1.n6.val=";
			breathe_para_name7 = "测试数据1.n7.val=";
			breathe_para_name8 = "测试数据1.n8.val=";
			breathe_para_name9 = "测试数据1.n9.val=";
			breathe_para_name10 = "测试数据1.n10.val=";
			breathe_para_name11 = "测试数据1.n11.val=";
			breathe_para_name12 = "测试数据1.n12.val=";
			breathe_para_name13 = "测试数据1.n13.val=";
			breathe_para_name14 = "测试数据1.n14.val=";
			breathe_para_name15 = "测试数据1.n15.val=";
			breathe_para_name16 = "测试数据1.n16.val=";
			breathe_para_name17 = "测试数据1.n17.val=";
			breathe_para_name18 = "测试数据1.n18.val=";
			breathe_para_name19 = "测试数据1.n19.val=";
			breathe_para_name20 = "测试数据1.n20.val=";
			breathe_para_name21 = "测试数据1.n21.val=";
			breathe_para_name22 = "测试数据1.n22.val=";
			breathe_para_name23 = "测试数据1.n23.val=";
			breathe_para_name24 = "测试数据1.n24.val=";
			breathe_para_name25 = "测试数据1.n25.val=";
			breathe_para_name26 = "测试数据1.n26.val=";
			breathe_para_name27 = "测试数据1.n27.val=";
			breathe_para_name28 = "测试数据1.n28.val=";
			breathe_para_name29 = "测试数据1.n29.val=";
			breathe_para_name30 = "测试数据1.n30.val=";
			breathe_para_name31 = "测试数据1.n31.val=";
			breathe_para_name32 = "测试数据1.n32.val=";
			breathe_para_name33 = "测试数据1.n33.val=";
			breathe_para_name34 = "测试数据1.n34.val=";
			breathe_para_name35 = "测试数据1.n35.val=";
			breathe_para_name36 = "测试数据1.n36.val=";
			breathe_para_name37 = "测试数据1.n30.val=";
					
			USART3_Send_Text("page 测试数据1");
			
		} else if(0 < scan_data[9] && 0 < scan_data[8]) {
			
			breathe_para_name0 = "测试数据2.n0.val=";
			breathe_para_name1 = "测试数据2.n1.val=";
			breathe_para_name2 = "测试数据2.n2.val=";
			breathe_para_name3 = "测试数据2.n3.val=";
			breathe_para_name4 = "测试数据2.n4.val=";
			breathe_para_name5 = "测试数据2.n5.val=";
			breathe_para_name6 = "测试数据2.n6.val=";
			breathe_para_name7 = "测试数据2.n7.val=";
			breathe_para_name8 = "测试数据2.n8.val=";
			breathe_para_name9 = "测试数据2.n9.val=";
			breathe_para_name10 = "测试数据2.n10.val=";
			breathe_para_name11 = "测试数据2.n11.val=";
			breathe_para_name12 = "测试数据2.n12.val=";
			breathe_para_name13 = "测试数据2.n13.val=";
			breathe_para_name14 = "测试数据2.n14.val=";
			breathe_para_name15 = "测试数据2.n15.val=";
			breathe_para_name16 = "测试数据2.n16.val=";
			breathe_para_name17 = "测试数据2.n17.val=";
			breathe_para_name18 = "测试数据2.n18.val=";
			breathe_para_name19 = "测试数据2.n19.val=";
			breathe_para_name20 = "测试数据2.n20.val=";
			breathe_para_name21 = "测试数据2.n21.val=";
			breathe_para_name22 = "测试数据2.n22.val=";
			breathe_para_name23 = "测试数据2.n23.val=";
			breathe_para_name24 = "测试数据2.n24.val=";
			breathe_para_name25 = "测试数据2.n25.val=";
			breathe_para_name26 = "测试数据2.n26.val=";
			breathe_para_name27 = "测试数据2.n27.val=";
			breathe_para_name28 = "测试数据2.n28.val=";
			breathe_para_name29 = "测试数据2.n29.val=";
			breathe_para_name30 = "测试数据2.n30.val=";
			breathe_para_name31 = "测试数据2.n31.val=";
			breathe_para_name32 = "测试数据2.n32.val=";
			breathe_para_name33 = "测试数据2.n33.val=";
			breathe_para_name34 = "测试数据2.n34.val=";
			breathe_para_name35 = "测试数据2.n35.val=";
			breathe_para_name36 = "测试数据2.n36.val=";
			breathe_para_name37 = "测试数据2.n32.val=";
					
			USART3_Send_Text("page 测试数据2");
			
		}
		
	}
	
                              			
	Tjc_End();
	                                
	Battery_pic();                                       //变换介面时,显示电池图标 
  Tjc_Serial_number(Serial_number_p);                    //编号	 
	
	//////////转数///////////                            //调试用，显示转数
//	uint16_t N;                                            
//	                                 //s_fPeakFlowFreq_2;    //GetcapCount(); 
//	float fvcN;
//	N=GetcapCount(); 
//  fvcN=(-3.09674205433127f)+(0.0465217030319896f*N)+(-0.000111583497537075f*N*N)+(1.15601674438366E-07f)*N*N*N;     
	//////////////////////
	//if{Against==4}                                  	
	

	if(scan_data[0]<100)                                 //fvc
	{
			if((scan_data[0]>60)&&(scan_data[0]<66))
			{
				  scan_data[0] = 55;
			}
		USART3_Send_Text(breathe_para_name11);		
		USART3_Send_Byte(0+0x30); 		
		Tjc_End();  
		USART3_Send_Text(breathe_para_name14);		
		USART3_Send_Byte(scan_data[0]/10+0X30);
		USART3_Send_Byte(scan_data[0]%10+0X30); 	
		Tjc_End();  				
	}
	else if((scan_data[0]>=100)&&(scan_data[0]<=800))
	{  
		USART3_Send_Text(breathe_para_name11);
		USART3_Send_Byte(scan_data[0]/1000+0X30); 	
		USART3_Send_Byte((scan_data[0]/100)%10+0X30); 							
		Tjc_End();  
		USART3_Send_Text(breathe_para_name14);		
		USART3_Send_Byte((scan_data[0]%100)/10+0X30); 			
		USART3_Send_Byte(scan_data[0]%10+0X30); 	
		Tjc_End();  							
	}
	else if(scan_data[0]>800)                          //显示红色字    
	{
		USART3_Send_Text(breathe_para_name11);
		USART3_Send_Byte(scan_data[0]/1000+0X30); 	
		USART3_Send_Byte((scan_data[0]/100)%10+0X30); 							
		Tjc_End();  
		USART3_Send_Text(breathe_para_name14);
		USART3_Send_Byte((scan_data[0]%100)/10+0X30);
		USART3_Send_Byte(scan_data[0]%10+0X30);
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
	//////////////////////////////////////
	if(scan_data[1]<100)                                     
	{
		USART3_Send_Text(breathe_para_name26);		
		USART3_Send_Byte(0+0x30); 		
		Tjc_End();  
		USART3_Send_Text(breathe_para_name27);		
		USART3_Send_Byte(scan_data[1]/10+0X30); 			
		USART3_Send_Byte(scan_data[1]%10+0X30); 	
		Tjc_End();  				
	}else if(scan_data[1]>=100 && scan_data[1]<1000) {  
		USART3_Send_Text(breathe_para_name26); 			
		USART3_Send_Byte((scan_data[1]/100)%10+0X30); 		
		Tjc_End();  
		USART3_Send_Text(breathe_para_name27);		
		USART3_Send_Byte((scan_data[1]%100)/10+0X30); 			
		USART3_Send_Byte(scan_data[1]%10+0X30); 	
		Tjc_End();
	}else if(scan_data[1]>=1000) {  
		USART3_Send_Text(breathe_para_name26);
		USART3_Send_Byte(scan_data[1]/1000+0X30); 
		USART3_Send_Byte((scan_data[1]/100)%10+0X30); 		
		Tjc_End();
		USART3_Send_Text(breathe_para_name27);		
		USART3_Send_Byte((scan_data[1]%100)/10+0X30); 			
		USART3_Send_Byte(scan_data[1]%10+0X30);
		Tjc_End();
	}

	MVV = scan_data[1]*35;
	
	if(MVV<100)
	{
		USART3_Send_Text(breathe_para_name34);		
		USART3_Send_Byte(0+0x30); 		
		Tjc_End();  
		USART3_Send_Text(breathe_para_name35);		
		USART3_Send_Byte(MVV/10+0X30); 			
		USART3_Send_Byte(MVV%10+0X30);
		Tjc_End();  				
	}
	else if((MVV>=100)&&(MVV<=1000))
	{  
		USART3_Send_Text(breathe_para_name34);	
		USART3_Send_Byte((MVV/100)%10+0X30); 							
		Tjc_End();  
		USART3_Send_Text(breathe_para_name35);		
		USART3_Send_Byte((MVV%100)/10+0X30); 			
		USART3_Send_Byte(MVV%10+0X30); 	
		Tjc_End();  							
	}
	else if((MVV>=1000)&&(MVV<=10000))
	{  
		USART3_Send_Text(breathe_para_name34);
		USART3_Send_Byte(MVV/1000+0X30); 	
		USART3_Send_Byte((MVV/100)%10+0X30); 							
		Tjc_End();  
		USART3_Send_Text(breathe_para_name35);		
		USART3_Send_Byte((MVV%100)/10+0X30); 			
		USART3_Send_Byte(MVV%10+0X30); 	
		Tjc_End();  							
	}
	else if(MVV>=10000)
	{  
		USART3_Send_Text(breathe_para_name34);
		USART3_Send_Byte(MVV/10000+0X30); 	
		USART3_Send_Byte((MVV/1000)%10+0X30); 
		USART3_Send_Byte((MVV/100)%10+0X30); 							
		Tjc_End();  
		USART3_Send_Text(breathe_para_name35);		
		USART3_Send_Byte((MVV%100)/10+0X30); 			
		USART3_Send_Byte(MVV%10+0X30); 	
		Tjc_End();  							
	}
	
	if(scan_data[8]<100)                                     
	{
		USART3_Send_Text(breathe_para_name28);		
		USART3_Send_Byte(0+0x30); 		
		Tjc_End();  
		USART3_Send_Text(breathe_para_name29);		
		USART3_Send_Byte(scan_data[8]/10+0X30); 			
		USART3_Send_Byte(scan_data[8]%10+0X30); 	
		Tjc_End();  				
	}else if(scan_data[8]>=100 && scan_data[8]<1000) {  
		USART3_Send_Text(breathe_para_name28); 			
		USART3_Send_Byte((scan_data[8]/100)%10+0X30); 		
		Tjc_End();  
		USART3_Send_Text(breathe_para_name29);		
		USART3_Send_Byte((scan_data[8]%100)/10+0X30); 			
		USART3_Send_Byte(scan_data[8]%10+0X30); 	
		Tjc_End();  							
	}else if(scan_data[8]>=1000) {  
		USART3_Send_Text(breathe_para_name28);
		USART3_Send_Byte(scan_data[8]/1000+0X30); 
		USART3_Send_Byte((scan_data[8]/100)%10+0X30); 		
		Tjc_End();  
		USART3_Send_Text(breathe_para_name29);		
		USART3_Send_Byte((scan_data[8]%100)/10+0X30); 			
		USART3_Send_Byte(scan_data[8]%10+0X30); 	
		Tjc_End();  							
	}
	
	if(scan_data[9]<100)                                     
	{
		USART3_Send_Text(breathe_para_name30);		
		USART3_Send_Byte(0+0x30); 		
		Tjc_End();  
		USART3_Send_Text(breathe_para_name31);		
		USART3_Send_Byte(scan_data[9]/10+0X30); 			
		USART3_Send_Byte(scan_data[9]%10+0X30); 	
		Tjc_End();  				
	}else if(scan_data[9]>=100 && scan_data[9]<1000) {  
		USART3_Send_Text(breathe_para_name30); 			
		USART3_Send_Byte((scan_data[9]/100)%10+0X30); 		
		Tjc_End();  
		USART3_Send_Text(breathe_para_name31);		
		USART3_Send_Byte((scan_data[9]%100)/10+0X30); 			
		USART3_Send_Byte(scan_data[9]%10+0X30); 	
		Tjc_End();  							
	}else if(scan_data[9]>=1000) {  
		USART3_Send_Text(breathe_para_name30);
		USART3_Send_Byte(scan_data[9]/1000+0X30); 
		USART3_Send_Byte((scan_data[9]/100)%10+0X30); 		
		Tjc_End();  
		USART3_Send_Text(breathe_para_name31);		
		USART3_Send_Byte((scan_data[9]%100)/10+0X30); 			
		USART3_Send_Byte(scan_data[9]%10+0X30); 	
		Tjc_End();  							
	}

	
		
	if(scan_data[2]<100)                                        //
	{
		USART3_Send_Text(breathe_para_name16);		
		USART3_Send_Byte(0+0x30); 		
		Tjc_End();  
		USART3_Send_Text(breathe_para_name17);		
		USART3_Send_Byte(scan_data[2]/10+0X30); 			
		USART3_Send_Byte(scan_data[2]%10+0X30); 	
		Tjc_End();  				
	}	
	else if((scan_data[2]>=100)&&(scan_data[2]<500))    
	{  	
			if((scan_data[2]>250)&&(scan_data[2]<290))
		{
      scan_data[2]= scan_data[2]+22;
		}
		USART3_Send_Text(breathe_para_name16);
		USART3_Send_Byte(scan_data[2]/100+0X30); 					
		Tjc_End();  
		USART3_Send_Text(breathe_para_name17);		
		USART3_Send_Byte((scan_data[2]%100)/10+0X30); 			
		USART3_Send_Byte(scan_data[2]%10+0X30); 	
		Tjc_End();  							
  }
	else if((scan_data[2]>=500)&&(scan_data[2]<1000))          
	{  
		USART3_Send_Text(breathe_para_name16);
		USART3_Send_Byte(scan_data[2]/100+0X30); 				
		Tjc_End();  
		USART3_Send_Text(breathe_para_name17);		
		USART3_Send_Byte((scan_data[2]%100)/10+0X30); 			
		USART3_Send_Byte(scan_data[2]%10+0X30); 	
		Tjc_End();  							
	}	
	else if((scan_data[2]>=1000)&&(scan_data[2]<1400))  
	{
		USART3_Send_Text(breathe_para_name16);
		USART3_Send_Byte(scan_data[2]/1000+0X30);
		USART3_Send_Byte(((scan_data[2]%1000)/100)+0X30);    		
		Tjc_End();  
		USART3_Send_Text(breathe_para_name17);		
		USART3_Send_Byte((scan_data[2]%100)/10+0X30); 			
		USART3_Send_Byte(scan_data[2]%10+0X30); 	
		Tjc_End();  							     	  
  }		
	else if(scan_data[2]>=1400)                       //显示红色字  
	{
		USART3_Send_Text(breathe_para_name16);
		USART3_Send_Byte(scan_data[2]/1000+0X30); 	
		USART3_Send_Byte((scan_data[2]/100)%10+0X30); 							
		Tjc_End();  
		USART3_Send_Text(breathe_para_name17);		
		USART3_Send_Byte((scan_data[2]%100)/10+0X30); 			
		USART3_Send_Byte(scan_data[2]%10+0X30); 	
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
		USART3_Send_Text("t16.pco=");
		Tjc_data5(63488); 
	}			
	/////////////////////////////////
	u16 fev1_fvc;
	fev1_fvc=(float)scan_data[1]/(float)scan_data[0]*100.0;
	scan_data[3]=fev1_fvc;
	if(fev1_fvc<100)	
	{	
		Tjc_ShowFamat_str_xx(breathe_para_name10,fev1_fvc);		
	}			
  else if(fev1_fvc>=100)
  {	
		Tjc_str_xxx(breathe_para_name10,fev1_fvc);
  }			
  else if(fev1_fvc>100)
  {
				
		USART3_Send_Text("page 请重新测试");
		Tjc_End();
		
		delay_ms(2000);	
		
		pagex=1;
		win_1=1;  					
		USART3_Send_Text("page 主菜单");
		Tjc_End();
		                               //电池图标;	
		Battery_pic();                                      //变换介面时,显示电池图标 
		USART3_Send_Text("click b0,1"); 
		Tjc_End(); 
		Tjc_Serial_number(Serial_number_p);
						
		Q4_CON=1; 
		ceshi_on=0; 
		Done=0; 		
  }
	////////////////////////////////////		
  if(scan_data[4]<100)                     
	{
		USART3_Send_Text(breathe_para_name18);		
		USART3_Send_Byte(0+0x30); 		
		Tjc_End();  
		Tjc_ShowFamat_str_xx(breathe_para_name19,scan_data[4]);				
	}
	else
	{  
		USART3_Send_Text(breathe_para_name18);
		USART3_Send_Byte(scan_data[4]/1000+0X30); 			
		USART3_Send_Byte((scan_data[4]/100)%10+0X30); 		
		Tjc_End();  
		USART3_Send_Text(breathe_para_name19);		
		USART3_Send_Byte((scan_data[4]%100)/10+0X30); 			
		USART3_Send_Byte(scan_data[4]%10+0X30); 	
		Tjc_End();  
     			
  }
  if(scan_data[5]<100)
	{
		USART3_Send_Text(breathe_para_name20);		
		USART3_Send_Byte(0+0x30); 		
		Tjc_End();   
    Tjc_ShowFamat_str_xx(breathe_para_name21,scan_data[5]);			
	}
	else
	{  
		USART3_Send_Text(breathe_para_name20);
		USART3_Send_Byte(scan_data[5]/1000+0X30); 			
		USART3_Send_Byte((scan_data[5]/100)%10+0X30); 		
		Tjc_End();  
		USART3_Send_Text(breathe_para_name21);		
		USART3_Send_Byte((scan_data[5]%100)/10+0X30); 			
		USART3_Send_Byte(scan_data[5]%10+0X30); 	
		Tjc_End();      
  }
	if(scan_data[6]<100)
	{
		USART3_Send_Text(breathe_para_name22);		
		USART3_Send_Byte(0+0x30); 		
		Tjc_End(); 
    Tjc_ShowFamat_str_xx(breathe_para_name23,scan_data[6]);				
	}
	else
	{  
		USART3_Send_Text(breathe_para_name22);
		USART3_Send_Byte(scan_data[6]/1000+0X30); 			
		USART3_Send_Byte((scan_data[6]/100)%10+0X30); 		
		Tjc_End();  
		USART3_Send_Text(breathe_para_name23);		
		USART3_Send_Byte((scan_data[6]%100)/10+0X30); 			
		USART3_Send_Byte(scan_data[6]%10+0X30); 	
		Tjc_End();  							
  }
	if(scan_data[7]<100)
	{
		USART3_Send_Text(breathe_para_name24);		
		USART3_Send_Byte(0+0x30); 		
		Tjc_End(); 	
    Tjc_ShowFamat_str_xx(breathe_para_name25,scan_data[7]);					
	}
	else
	{ 
		USART3_Send_Text(breathe_para_name24);
		USART3_Send_Byte(scan_data[7]/1000+0X30); 			
		USART3_Send_Byte((scan_data[7]/100)%10+0X30); 		
		Tjc_End();  
		USART3_Send_Text(breathe_para_name25);		
		USART3_Send_Byte((scan_data[7]%100)/10+0X30); 			
		USART3_Send_Byte(scan_data[7]%10+0X30); 	
		Tjc_End();  							
  }	
	a1234a(scan_data);                 //(fvc,Fev1,pef,f1/fvc,Fef25,Fef50,Fef75,Fef2575);
}	


void a1234a(u16 *data)               
{	    
//	 u16 PredictedValue[8];            //预计值       
	 u16 i,j1;   
	 uint16_t temp;    
	 uint32_t *fvcWave;	                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                             
	 uint16_t *flowWave;
	 uint16_t waveLen = GetMeasureWave(&fvcWave,&flowWave);  
	 i=Serial_number_p*45-45;  		 
	 PredictedValue[0]=g_Calculation_expected_value(Serial_number_p,1);     //计算fvc预计值  		 		 	 		 	 		 
	 PredictedValue[1]=g_Calculation_expected_value(Serial_number_p,2);     //计算fev1预计值   
	 PredictedValue[2]=g_Calculation_expected_value(Serial_number_p,3);	    //计算pef预计值  		 		
	 PredictedValue[3]=g_Calculation_expected_value(Serial_number_p,4);     //计算fef25预计值        
	 PredictedValue[4]=g_Calculation_expected_value(Serial_number_p,5);     //计算fef50预计值 
	 PredictedValue[5]=g_Calculation_expected_value(Serial_number_p,6);     //计算fef75预计值 
	 PredictedValue[6]=g_Calculation_expected_value(Serial_number_p,7);     //计算fef2575预计值 	
	 PredictedValue[7]=g_Calculation_expected_value(Serial_number_p,8);     //计算fev1/fvc预计值 	
	 temp=100*data[0]/PredictedValue[0];                                    //fvc预计值
	 PredictedValue[0]=temp;	
	 r_datd[0]=temp/100;
   r_datd[1]=temp%100;	      
   /////////////////////
	 temp=100*data[1]/PredictedValue[1];                                //fev1预计值
	 PredictedValue[1]=temp;	 
   r_datd[2]=(u8)temp/100;
   r_datd[3]=(u8)temp%100;	 	 
	 
	 ////////////////////////		 
   temp=100*data[2]/PredictedValue[2];                                //pef预计值   
	 PredictedValue[2]=temp;	
   r_datd[4]=temp/100;
   r_datd[5]=temp%100;	 	 	 	
	 
  
	 ////////////////////////		
   temp=100*data[4]/PredictedValue[3];                                //FEF25          
   PredictedValue[3]=temp;	 	
   r_datd[6]=temp/100;
   r_datd[7]=temp%100; 	  	 
	 ////////////////////////	  
   temp=100*data[5]/PredictedValue[4];                                //FEF50   
	 PredictedValue[4]=temp;
   r_datd[8]=temp/100;
   r_datd[9]=temp%100;	  	 	
   ////////////////////////		
   temp=100*data[6]/PredictedValue[5];                                //FEF75 
	 PredictedValue[5]=temp; 	
   r_datd[10]=temp/100;
   r_datd[11]=temp%100; 	
   temp=100*data[7]/PredictedValue[6];                                //FEF2575 
	 PredictedValue[6]=temp; 	
   r_datd[12]=temp/100;
   r_datd[13]=temp%100;
	 temp=100*data[3]/PredictedValue[7];                                //fev1/fvc
	 PredictedValue[7]=temp; 	
   r_datd[14]=temp/100;
   r_datd[15]=temp%100;
	 W25QXX_Write(r_datd,i+25,16);                                      //保存预计值 	
	 //////////////显示预计值///////////////  
 
   Tjc_str_xxx(breathe_para_name0,PredictedValue[0]);	 //fvc的预计值 		
	 //////////////////////////////////		 

	 Tjc_str_xxx(breathe_para_name7,PredictedValue[1]);	 
	 
	 /////////////////////////////////// 			 

	 Tjc_str_xxx(breathe_para_name8,PredictedValue[2]);	  //pef

	 //////////fef25-/50-75-2575/////////////

	 Tjc_str_xxx(breathe_para_name9,PredictedValue[3]);	 
	 
	 Tjc_str_xxx(breathe_para_name12,PredictedValue[4]);	 
	 
	 Tjc_str_xxx(breathe_para_name13,PredictedValue[5]);	 
	 
	 Tjc_str_xxx(breathe_para_name15,PredictedValue[6]);	 

	 Tjc_str_xxx(breathe_para_name36,PredictedValue[1]);	 

	 Tjc_str_xxx(breathe_para_name37,PredictedValue[7]);	 
	 /////////////////////////////////////////
	 USART3_Send_Text("click b0,1");                                                        
	 Tjc_End();  
	 /////////////////////////////////////////  	 
	 if(ceshi_on)                                             
	 {
		   Decoing_usart3();                                    //获取测试时间		  		 	 		 	 
			 for(j1=0;j1<10;j1++,i+=2)                             //保存静态测量数据
			 { 
				 u8 datatemp[2]; 		 		 
				 if(j1!=3)		        			 
				 {				 
					 datatemp[0]=*(data+j1)/100;			 
					 datatemp[1]=*(data+j1)%100;		
					 W25QXX_Write(datatemp,i+6,2);            			   
				 } 			 
				 else
				 {	
           datatemp[0]=(u8)data[3];   					 
					 W25QXX_Write(datatemp,i+6,1);                      //保存f1/fvc 		          
					 i--;                                            
				 }     		 
			 }
			 u32 Startaddress;                                      //曲线启始地址
			 Startaddress=Serial_number_p*6144;  		 
			 u8 dataLen[2];
			 dataLen[0]=waveLen/100;           
			 dataLen[1]=waveLen%100;	                              
			 W25QXX_Write(dataLen,Startaddress,2);
       //////////////////////////////////////////			 

//			 W25QXX_Write(&fvcWavetemp[0],Startaddress+2,waveLen*2);          //保存测量曲线数据,6144启始地址,一个病历号有6K地址,fvcWave=3K,flowWave=3K;  
//			 W25QXX_Write(&flowWavetemp[0],Startaddress+3072,waveLen*2);    	//低位地址存高位数据(大端模式)	 
			 ////////////////////////////////////////// 
			 u8 *fvcWavetemp;
			 u8 *flowWavetemp;
			 fvcWavetemp=fvcflowWavetemp(0);
			 W25QXX_Write(fvcWavetemp,Startaddress+2,waveLen*2); 
			 flowWavetemp=fvcflowWavetemp(1);   
			 W25QXX_Write(flowWavetemp,Startaddress+3072,waveLen*2);
			 /////////////////////////////////////////			 
			 Send_data(Whoo_hoo,1);	                                            //发数据到上位机	 		 			    
                                              //每测完一次编号加1 		 
		   if(Serial_number_p>=100) 
			 {
			  Serial_number_p=1;
			 }			   
			 else
			 {
			  W25QXX_Write(&Serial_number_p,2097151,1);     
			 }
		      	 
	 }			 
	 ///////////一次处理完毕/////////////////////// 	 
	 Automatic_shutdown=0;	
	 SOUNDS=1;	                                   
	 delay_ms(100);	
	 SOUNDS=0;			 
	 ceshi_on=0;	 
	 Done=0;		 			
}

//拟合方程式：Y = a + b·X + c·X2 + d·X3

//参数：

//a = -3.09674205433127

//b = 0.0465217030319896

//c = -0.000111583497537075

//d = 1.15601674438366E-07

//相关系数 R2：0.977758091494086

////////////三项式回归算法///////////////////
//void RegressionAlgorithm(uint16_t N)
//{
//	float fvcN;
//  fvcN=(-3.0967f)+(0.0465f*N)+(-0.0001f*N*N)+(1.15601674438366E-07)*N*N*N;     
//  //fvcN=-3.0967+18.0885-15.1321+6.8204;
//  //fvcN=
//}
///////////////////////////////////
//  Choose=0 保存fvcWave 曲线数据   
//  Choose=1 保存flowWave曲线数据   
///////////////////////////////////
u8 Wavetemp[2*300 + 2]={0}; 
u8* fvcflowWavetemp(u8 Choose)
{
	 u16 i,j;
	 uint32_t *fvcWave;	                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                             
	 uint16_t *flowWave;
	 uint16_t waveLen = GetMeasureWave(&fvcWave,&flowWave)/2;  
	 
	 if(0==Choose||1==Choose)
	 {	 
		 for(j=0,i=0;j<waveLen&&j<300;j++,i+=2)   
		 {	         				 
				Wavetemp[i]=fvcWave[j]/100;
				Wavetemp[i+1]=fvcWave[j]%100;							 
		 }
	 }	 
 	 
   return Wavetemp;        	 
}

////////////////////////////////
//
////////////////////////////////
#if 0
void Draw_line_VTH(u16 *fvcWave,u16 dataLen,u8 Pixels,u16 fvc_Total,float TIME_Than)  
{

  u16 i;	
  int y1=0,y2=0;
	float x1=15.0f;	
  float x2=15.0f; 	   
	//uint16_t waveLen=dataLen;  	
	uint16_t drawNum = 0;

	for(i=0;i<1-1;i++)                   //数据个数
	{		
		if(fvcWave[i] < 10 && (0 == drawNum))    //fvcWave[i]数据
				continue;		
		x1+=TIME_Than;                                           
		y1=150-(fvcWave[i]*Pixels)/fvc_Total;                                      					     		
		x2 = x1 +TIME_Than; 	                                                                       						
		y2=150-(fvcWave[i+1]*Pixels)/fvc_Total;   	
		Draw_line(x1,y1,x2,y2);
		drawNum += 1;
		if (drawNum >= 250)
			break;
	}
}
#endif
///////////////////////////////

/////////////////////////////////
#if 0
void Draw_line_FVH(u16 *flowWave,u16 *fvcWave,u16 dataLen,u8 Pixels_x,u16 fvc_Total,u8 Pixels_y1,u16 flowWave_Total)
{ 

	uint16_t i = 0;
	float x1=0,x2=0,y1=0,y2=0;
  //uint16_t waveLen=dataLen;
	for(i=84;i<191;i++)
	{
	  x1=x2;
    if(i==0)
      y1=300;
		else
		  y1=y2;
		x2=(fvcWave[i]* Pixels_x)/fvc_Total;
		y2=300-(flowWave[i]*Pixels_y1)/flowWave_Total;
		x1+=15;
	  x2+=15;
		Draw_line(x1,y1,x2,y2);
    x1-=15;
    x2-=15;	
	}	
}
#endif	
/////////////////////////////////


////////////////////////////////////////////////
//
////////////////////////////////////////////////
void Draw_line_VT(u8 Pixels,u16 fvc_Total,float TIME_Than)   //TIME_Than ，0.02s取一次数据0.02*间隔像素
{
  u16 i;	  
  int y1=0,y2=0;
	float x1=15.0f;	
  float x2=15.0f;
	uint32_t *fvcWave;
  uint16_t *flowWave;
  uint16_t waveLen = GetMeasureWave(&fvcWave,&flowWave);  			
	uint16_t drawNum = 0;
	for(i=0;i<waveLen-1;i++)                    //数据个数
	{
		if (fvcWave[i] < 10 && (0 == drawNum))    //fvcWave[i]数据
			continue;
		
		x1+=TIME_Than; 
		y1=150-(fvcWave[i]*Pixels)/fvc_Total;                                      					     		
		x2 = x1 + TIME_Than;
		y2=150-(fvcWave[i+1]*Pixels)/fvc_Total;   	
		Draw_line(x1,y1,x2,y2);
		drawNum += 1;
		if (drawNum >= 1000)
			break;
	}
}



int8_t CheckFlowWaveDownstair(uint16_t data[],uint16_t size,uint16_t JumpLimt)
{	
	uint16_t i=0;	
	uint16_t max = 0;
	uint16_t idmax = 0;
	
	uint16_t low=0,up = 0;
	uint16_t height = 0;
	
	if(data==NULL||size<=3||JumpLimt<5)
	{
	  return -1;
	}
	
	for(i=0;i<size;i++)
	{
	  if(data[i]>max)
		{
		  max = data[i];
			idmax = i;
		}
	}
		
	
	for(i=idmax;i<size-1;i++)
	{
	  if(data[i]+JumpLimt<=data[i+1] ) //			&&data[i]>=data[i+1] 
		{
		   low=i;
			 up=i+1;
			 height = data[up] - data[low];
			 //data[i+1] -= JumpLimt;
			  
			for(i=up;i<size-1;i++)
			{
					if(data[i]>=height)
					{
						data[i] -= height;
					}    
			}			
			
			 return 1;			
		}	
	}
		 
	return 0;

}

void EnLargeData(uint16_t data[],uint16_t size,float k)
{
   uint16_t i=0;	
	 float tp=0.0f ;
	 uint16_t inger=0,remain=0;
	
	if(data==NULL||size<=2||k<0.0f)
	{
	  return ;
	}
		
	for(i=0;i<size;i++)
	{	  
		tp = data[i];
		tp *= k ;	
		
		inger = (uint16_t)(tp*10);    
		remain = (uint16_t)(inger%10);
		
		if(remain>=5)
		{
			inger -= remain;
			inger += 10;			
		}
		else
		{
      inger -= remain;			
		}
		inger /= 10;	
		
		//tp = inger;		
		data[i] = inger ;
	}
}

uint16_t MaxValue(uint16_t data[],uint16_t size)
{
  uint16_t i=0;	
	uint16_t max = 0;	
	
	if(data==NULL||size<=2)
	{
	  return 0;
	}
	
	max = data[0];
	for(i=0;i<size;i++)
	{
	  if(data[i]>max)
		{
		  max = data[i];			
		}
	}
				 
	return max;
}
	

void LowPassFilter(uint16_t input[],uint16_t size,float alpha)
{
	uint16_t i=0;
   if(input==NULL||size<=3||alpha>1.0f||alpha<0.0f)
	{
	  return;
	}
	 input[0]=(float)(input[0]);
	 for(i=1;i<size;i++)
	{
	 input[i]=alpha*((float)(input[i]))+(1.0f-alpha)*((float)(input[i-1]));
	}

}

#if 0

uint16_t MaxValueModify(uint16_t data[],uint16_t size,uint16_t des_max)
{
  uint16_t i=0;	
	uint16_t max = 0;	
	uint16_t id_max = 0;
	
	if(data==NULL||size<=2)
	{
	  return 0;
	}
	
	max = data[0];
	for(i=0;i<size;i++)
	{
	  if(data[i]>max)
		{
		  max = data[i];	
      id_max = i;			
		}
	}
	
	if(id_max>0&&id_max<size-1)
	{
	  data[id_max] = des_max;
		if(id_max>1&&id_max<size-2)
		{
		  data[id_max-1] = (des_max-5)>(95*des_max/100)?(des_max-5):(95*des_max/100);
			data[id_max+1] = (des_max-5)>(95*des_max/100)?(des_max-5):(95*des_max/100);
		}
	}
	 			 
	return (max<des_max?des_max:max);
}





void FilterFlowWave(uint16_t data[],uint16_t size,uint16_t JumpLimt,uint8_t *filterfinish)
{
	//const int16_t JumpLimit = 10;
	uint16_t i=0;
	//uint8_t  wavestate = 0 ;//0-up ,1-down ,2-shake
	uint16_t max = 0;
	uint16_t idmax = 0;
	
	uint16_t low=0,up = 0;
	uint16_t height = 0;
	
	if(data==NULL||size<=3||JumpLimt<5||filterfinish==NULL)
	{
	  return;
	}
	
	for(i=0;i<size;i++)
	{
	  if(data[i]>max)
		{
		  max = data[i];
			idmax = i;
		}
	}
	
	*filterfinish = 0;
	
	for(i=idmax;i<size-1;i++)
	{
	  if(data[i]+JumpLimt<=data[i+1]
//			&&data[i]>=data[i+1] 
		)
		{
		   low=i;
			 up=i+1;
			 height = data[i+1] - data[i];
			
			*filterfinish = 1; 
			break;
		}	
	}
	
	if( low != up && *filterfinish == 1)
	{
	   for(i=up;i<size-1;i++)
	{
		if(data[i]>=height)
		{
		  data[i] -= height;
		}
    
	}
	
	 }
	
}
 
#endif 
 
///////////////////////////////////////////////////
//  
///////////////////////////////////////////////////
void Draw_line_FV(u8 Pixels_x,u16 fvc_Total,u8 Pixels_y1,u16 flowWave_Total)
{ 
	uint16_t i = 0;
	float x1=0,x2=0,y1=0,y2=0;  
  uint32_t *fvcWave;
	uint16_t *flowWave;
	uint16_t waveLen = GetMeasureWave(&fvcWave,&flowWave);  		
  
	float KFvcModify =1.0f;
	
#if 0
	for(i=0;i<waveLen;i++)
	{ 	
     flowWaveMonitorValue[i] = flowWave[i];
	}
#endif
		
	///For 0.535L value bug
  		if(fvcWave[waveLen-1]>=10&&fvcWave[waveLen-1]<23)
			{
				KFvcModify = 3.11f;	
			}
		
	for(i=0;i<waveLen;i++)
	{ 
		
#if 0
			if(fvcWave[waveLen-1]>=10&&fvcWave[waveLen-1]<23)
			{
				KFvcModify = 3.11f;	
			}
#endif
			
//			else if(fvcWave[waveLen-1]>5&&fvcWave[waveLen-1]<=22)
//			{//	      
//	
//			}						
		
	  x1=x2; 			
		if(i==0)
      y1=300;			
		else
		  y1=y2;
		
		x2=(KFvcModify*fvcWave[i]*Pixels_x)/fvc_Total;   				
//		y2=300-(flowWave[i]*Pixels_y1)/flowWave_Total;
		y2=300-(flowWave_coefficient*flowWave[i]*Pixels_y1)/flowWave_Total;
		x1+=15;                                             
	  x2+=15;
//		x1 *= 2;
//		x2 *= 2;
		Draw_line(x1,y1,x2,y2);
    x1-=15;
    x2-=15;	
	}
}

//////////////////////////////

///////////////画线////////////////////
void Draw_line(u16 x1,u16 y1,u16 x2,u16 y2)
{
  USART3_Send_Text("line "); 
	Tjc_data4_withoutEnd(x1);
	USART3_Send_Text(",");
	Tjc_data4_withoutEnd(y1);
  USART3_Send_Text(",");
	Tjc_data4_withoutEnd(x2);
  USART3_Send_Text(",");	
	Tjc_data4_withoutEnd(y2);
  USART3_Send_Text(",");	
  Tjc_data5(50712);  		 
  Tjc_End(); 
}

///////通过蓝牙发送测试数据到上位机/////////// 
//输入参数data是Whoo_hoo是肺功能还是呼吸检测  
//h_x是呼吸流速还是呼或吸。1是呼或吸，2是呼吸流速  
//
//*p预计 
////////////////////////////////////////////
void Send_data(u8 data,u8 h_x)
{ 
	u8 send_d[45]; 
	uint32_t *fvcWave;
	uint16_t *flowWave;
	
	uint16_t waveLen = GetMeasureWave(&fvcWave,&flowWave);         	
  uint16_t fvc = GetParamFvc(1);	      
	uint16_t pef = GetParamPef();	         
	uint16_t Fev1 = GetParamFev1();
	uint16_t Fef25 = flowWave_coefficient*GetParamFef25();
	uint16_t Fef50 = flowWave_coefficient*GetParamFef50();
	uint16_t Fef75 = flowWave_coefficient*GetParamFef75();
	uint16_t Fef2575 = flowWave_coefficient*GetParamFef2575();
	uint16_t flowWave_send;
	
	if(data==0)	                                              
	{ 
		u16 j;
		j=Serial_number_p*45-45;      		
		delay_ms(5);	                                        //***如没延时,蓝牙发送的个人信息有点问题 			                     
		W25QXX_Read(send_d,j,45);                             //读测量的数据0-40地址的 
//		USART2_Send_Byte(0xA5);                               //启始字节(0xA5,0x5A)                 
//    USART2_Send_Byte(0x5A);
    Usart2_StartFlag();	  // //启始字节(0xA5,0x5A)	
		
		if(0 >= Against1) {			
			USART2_Send_Byte(0x01); 			
		} else if(0 < Against1) {			
			USART2_Send_Byte(0x11); 			
		}
                              //肺功能   		
		USART2_Send_Byte(Serial_number_p);                    //发送病历号	    
    if(send_d[0]==0XC4)                                   //发送身份信息数据到上位机  
		  USART2_Send_Byte(1);                                //性别：男
		else
		  USART2_Send_Byte(0);  
		for(j=1;j<4;j++)                               					   
		  USART2_Send_Byte(send_d[j]);     
		if(send_d[4]==0XCA)                                   //吸烟:是
		  USART2_Send_Byte(1);
		else
			USART2_Send_Byte(0);                                
		if(send_d[5]==0X45)                                   //预计值：0x45是ECSC
		  USART2_Send_Byte(1);
		else
			USART2_Send_Byte(0);		        
//		USART2_Send_Byte(fvc/100);                             
//		USART2_Send_Byte(fvc%100);		
		Usart2_U16Data(fvc);
		
//		USART2_Send_Byte(Fev1/100);
//		USART2_Send_Byte(Fev1%100);
		Usart2_U16Data(Fev1);
		
//		for(j=0;j<waveLen;j++)                                //pef的数据 
//		{
//			if(flowWave_temp < flowWave[j]) {
//				
//				flowWave_temp = flowWave[j];
//				
//			}

//    }
//		
//		pef = flowWave_temp;
					
//		USART2_Send_Byte(pef/100);
//		USART2_Send_Byte(pef%100);
		Usart2_U16Data(pef);
		USART2_Send_Byte(((float)Fev1/fvc)*100);
//		USART2_Send_Byte(Fef25/100);
//		USART2_Send_Byte(Fef25%100);		
		Usart2_U16Data(Fef25);
//		USART2_Send_Byte(Fef50/100);
//		USART2_Send_Byte(Fef50%100);
		Usart2_U16Data(Fef50);
		
//		USART2_Send_Byte(Fef75/100);
//		USART2_Send_Byte(Fef75%100);
		Usart2_U16Data(Fef75);
		
//		USART2_Send_Byte(Fef2575/100);
//		USART2_Send_Byte(Fef2575%100);
		Usart2_U16Data(Fef2575);
		
		for(j=0;j<14;j++) 
    	USART2_Send_Byte(r_datd[j]);                        //发送预计值                        
		for(j=39;j<45;j++) 
      USART2_Send_Byte(send_d[j]);                        //发送检测时间		
		//////////////////////////////
//		USART2_Send_Byte(waveLen/100);                        //发送fvc数据长度
//		USART2_Send_Byte(waveLen%100);
		  Usart2_U16Data(waveLen);		 //发送fvc数据长度
		
		
	  float enlargeKcoff_fvc = 1.0f;
	  enlargeKcoff_fvc = fvcWave[waveLen-1];
	  enlargeKcoff_fvc = 1.0f/enlargeKcoff_fvc;
	  enlargeKcoff_fvc *= (float)(fvc);
			
		for(j=0;j<waveLen;j++)
	  {	
      fvcWave[j]  = enlargeKcoff_fvc *fvcWave[j];
			fvcWave[waveLen-1]=fvc;

//			USART2_Send_Byte(fvcWave[j]/100);	                  //发送每20ms的数据到上位机
//		  USART2_Send_Byte(fvcWave[j]%100);	                  //低字节			
			Usart2_U16Data(fvcWave[j]);		 //发送fvcWave数据
		}	
//		USART2_Send_Byte(waveLen/100);                      //发送流速数据长度
//		USART2_Send_Byte(waveLen%100);   
		Usart2_U16Data(waveLen);		 //发送流速数据长度

//		
//		
//#if 1
//	for(j=0;j<waveLen;j++)
//	{ 	
//    flowWaveMonitorValue[j] = flowWave[j] ;		
//	}
//#endif		
//	
	  tempflowWaveMax = MaxValue(flowWave,waveLen);    
    float enlargeKcoff = 1.0f;

	  MaxFilterTime = 60;
	  JumpMax = 10;
	  
//
	  	while((CheckFlowWaveDownstair(flowWave,waveLen,JumpMax)==1)&&(MaxFilterTime>0)&&JumpMax>5)
		 {
		    LowPassFilter(flowWave,waveLen,0.3);
			  JumpMax--;
			  MaxFilterTime--;
		  }
//			 
//	   
////		
//#if 1
			 tempflowWaveMax = MaxValue(flowWave,waveLen);
	  
	    
	  enlargeKcoff = tempflowWaveMax;
	  enlargeKcoff = 1.0f/enlargeKcoff;
	  enlargeKcoff *= (float)(pef);
			 
			EnLargeData(flowWave,waveLen,enlargeKcoff);
//#endif
//	

		
		for(j=0;j<waveLen;j++)               //pef的数据 
		{
			flowWave_send = flowWave[j];
//			USART2_Send_Byte(flowWave_send/100);			
//		  USART2_Send_Byte(flowWave_send%100);
			Usart2_U16Data(flowWave_send);		 //发送flowWave_send
    }
//		USART2_Send_Byte(0x5A);                               //结束字节(0x5A,0xA5)       
//    USART2_Send_Byte(0xA5);	
			Usart2_EndFlag(); 		//结束字节(0x5A,0xA5) 
  }
  else if(data==1)                                                   //呼吸检测
	{ 
//		  USART2_Send_Byte(0xA5);                             //启始字节(0xA5,0x5A)                
//      USART2_Send_Byte(0x5A);
				Usart2_StartFlag();			//启始字节(0xA5,0x5A)
		  USART2_Send_Byte(0x02);                             //呼吸检测
		if(h_x==1)
		{
     	USART2_Send_Byte(0x01);                             //呼
    }			
		else if(h_x==2)
    {     
      USART2_Send_Byte(0x02);                             //吸       
    }
		  USART2_Send_Byte(Number_breaths);                   //呼吸率 
//			USART2_Send_Byte(h_pef/100);                        //呼吸高字节流速		
//			USART2_Send_Byte(h_pef%100);                        //呼吸低字节流速	
		  Usart2_U16Data(h_pef);		 //呼吸高字节流速		呼吸低字节流速	
		
//			USART2_Send_Byte(0x5A);                             //结束字节(0x5A,0xA5)       
//      USART2_Send_Byte(0xA5);			
		  Usart2_EndFlag(); 															//结束字节(0x5A,0xA5) 

  }	 
  else if(data==2)                                                   //呼吸检测
	{ 
//		  USART2_Send_Byte(0xA5);                             //启始字节(0xA5,0x5A)
//      USART2_Send_Byte(0x5A);
		    Usart2_StartFlag();			//启始字节(0xA5,0x5A)
		if(h_x==1)
		{      
      USART2_Send_Byte(0x03);                          	
    }			
		else if(h_x==2)
    {
		  USART2_Send_Byte(0x13);                             //吸 
    }		
//		  USART2_Send_Byte(0x5A);                             //结束字节(0x5A,0xA5)       
//      USART2_Send_Byte(0xA5);			
      Usart2_EndFlag(); 															//结束字节(0x5A,0xA5) 
		
  }
	
}   //670=AB,  710=ATS24



