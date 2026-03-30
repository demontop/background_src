#include "delay.h"
////////////////////////////////////////////////////////////////////////////////// 	 
//\u5982\u679c\u9700\u8981\u4f7f\u7528OS,\u5219\u5305\u62ec\u4e0b\u9762\u7684\u5934\u6587\u4ef6\u5373\u53ef.
#if SYSTEM_SUPPORT_OS
#include "includes.h"					//ucos \u4f7f\u7528	  
#endif


static u8  fac_us=0;							//us\u5ef6\u65f6\u500d\u4e58\u6570			   
static u16 fac_ms=0;							//ms\u5ef6\u65f6\u500d\u4e58\u6570,\u5728ucos\u4e0b,\u4ee3\u8868\u6bcf\u4e2a\u8282\u62cd\u7684ms\u6570
	
	
#if SYSTEM_SUPPORT_OS							//\u5982\u679cSYSTEM_SUPPORT_OS\u5b9a\u4e49\u4e86,\u8bf4\u660e\u8981\u652f\u6301OS\u4e86(\u4e0d\u9650\u4e8eUCOS).
//\u5f53delay_us/delay_ms\u9700\u8981\u652f\u6301OS\u7684\u65f6\u5019\u9700\u8981\u4e09\u4e2a\u4e0eOS\u76f8\u5173\u7684\u5b8f\u5b9a\u4e49\u548c\u51fd\u6570\u6765\u652f\u6301
//\u9996\u5148\u662f3\u4e2a\u5b8f\u5b9a\u4e49:
//    delay_osrunning:\u7528\u4e8e\u8868\u793aOS\u5f53\u524d\u662f\u5426\u6b63\u5728\u8fd0\u884c,\u4ee5\u51b3\u5b9a\u662f\u5426\u53ef\u4ee5\u4f7f\u7528\u76f8\u5173\u51fd\u6570
//delay_ostickspersec:\u7528\u4e8e\u8868\u793aOS\u8bbe\u5b9a\u7684\u65f6\u949f\u8282\u62cd,delay_init\u5c06\u6839\u636e\u8fd9\u4e2a\u53c2\u6570\u6765\u521d\u59cb\u54c8systick
// delay_osintnesting:\u7528\u4e8e\u8868\u793aOS\u4e2d\u65ad\u5d4c\u5957\u7ea7\u522b,\u56e0\u4e3a\u4e2d\u65ad\u91cc\u9762\u4e0d\u53ef\u4ee5\u8c03\u5ea6,delay_ms\u4f7f\u7528\u8be5\u53c2\u6570\u6765\u51b3\u5b9a\u5982\u4f55\u8fd0\u884c
//\u7136\u540e\u662f3\u4e2a\u51fd\u6570:
//  delay_osschedlock:\u7528\u4e8e\u9501\u5b9aOS\u4efb\u52a1\u8c03\u5ea6,\u7981\u6b62\u8c03\u5ea6
//delay_osschedunlock:\u7528\u4e8e\u89e3\u9501OS\u4efb\u52a1\u8c03\u5ea6,\u91cd\u65b0\u5f00\u542f\u8c03\u5ea6
//    delay_ostimedly:\u7528\u4e8eOS\u5ef6\u65f6,\u53ef\u4ee5\u5f15\u8d77\u4efb\u52a1\u8c03\u5ea6.

//\u672c\u4f8b\u7a0b\u4ec5\u4f5cUCOSII\u548cUCOSIII\u7684\u652f\u6301,\u5176\u4ed6OS,\u8bf7\u81ea\u884c\u53c2\u8003\u7740\u79fb\u690d
//\u652f\u6301UCOSII
#ifdef 	OS_CRITICAL_METHOD						//OS_CRITICAL_METHOD\u5b9a\u4e49\u4e86,\u8bf4\u660e\u8981\u652f\u6301UCOSII				
#define delay_osrunning		OSRunning			//OS\u662f\u5426\u8fd0\u884c\u6807\u8bb0,0,\u4e0d\u8fd0\u884c;1,\u5728\u8fd0\u884c
#define delay_ostickspersec	OS_TICKS_PER_SEC	//OS\u65f6\u949f\u8282\u62cd,\u5373\u6bcf\u79d2\u8c03\u5ea6\u6b21\u6570
#define delay_osintnesting 	OSIntNesting		//\u4e2d\u65ad\u5d4c\u5957\u7ea7\u522b,\u5373\u4e2d\u65ad\u5d4c\u5957\u6b21\u6570
#endif

//\u652f\u6301UCOSIII
#ifdef 	CPU_CFG_CRITICAL_METHOD					//CPU_CFG_CRITICAL_METHOD\u5b9a\u4e49\u4e86,\u8bf4\u660e\u8981\u652f\u6301UCOSIII	
#define delay_osrunning		OSRunning			//OS\u662f\u5426\u8fd0\u884c\u6807\u8bb0,0,\u4e0d\u8fd0\u884c;1,\u5728\u8fd0\u884c
#define delay_ostickspersec	OSCfg_TickRate_Hz	//OS\u65f6\u949f\u8282\u62cd,\u5373\u6bcf\u79d2\u8c03\u5ea6\u6b21\u6570
#define delay_osintnesting 	OSIntNestingCtr		//\u4e2d\u65ad\u5d4c\u5957\u7ea7\u522b,\u5373\u4e2d\u65ad\u5d4c\u5957\u6b21\u6570
#endif


//us\u7ea7\u5ef6\u65f6\u65f6,\u5173\u95ed\u4efb\u52a1\u8c03\u5ea6(\u9632\u6b62\u6253\u65adus\u7ea7\u5ef6\u8fdf)
void delay_osschedlock(void)
{
#ifdef CPU_CFG_CRITICAL_METHOD   			//\u4f7f\u7528UCOSIII
	OS_ERR err; 
	OSSchedLock(&err);						//UCOSIII\u7684\u65b9\u5f0f,\u7981\u6b62\u8c03\u5ea6\uff0c\u9632\u6b62\u6253\u65adus\u5ef6\u65f6
#else										//\u5426\u5219UCOSII
	OSSchedLock();							//UCOSII\u7684\u65b9\u5f0f,\u7981\u6b62\u8c03\u5ea6\uff0c\u9632\u6b62\u6253\u65adus\u5ef6\u65f6
#endif
}

//us\u7ea7\u5ef6\u65f6\u65f6,\u6062\u590d\u4efb\u52a1\u8c03\u5ea6
void delay_osschedunlock(void)
{	
#ifdef CPU_CFG_CRITICAL_METHOD   			//\u4f7f\u7528UCOSIII
	OS_ERR err; 
	OSSchedUnlock(&err);					//UCOSIII\u7684\u65b9\u5f0f,\u6062\u590d\u8c03\u5ea6
#else										//\u5426\u5219UCOSII
	OSSchedUnlock();						//UCOSII\u7684\u65b9\u5f0f,\u6062\u590d\u8c03\u5ea6
#endif
}

//\u8c03\u7528OS\u81ea\u5e26\u7684\u5ef6\u65f6\u51fd\u6570\u5ef6\u65f6
//ticks:\u5ef6\u65f6\u7684\u8282\u62cd\u6570
void delay_ostimedly(u32 ticks)
{
#ifdef CPU_CFG_CRITICAL_METHOD
	OS_ERR err; 
	OSTimeDly(ticks,OS_OPT_TIME_PERIODIC,&err);//UCOSIII\u5ef6\u65f6\u91c7\u7528\u5468\u671f\u6a21\u5f0f
#else
	OSTimeDly(ticks);						//UCOSII\u5ef6\u65f6
#endif 
}
 
//systick\u4e2d\u65ad\u670d\u52a1\u51fd\u6570,\u4f7f\u7528OS\u65f6\u7528\u5230
void SysTick_Handler(void)
{	
	if(delay_osrunning==1)					//OS\u5f00\u59cb\u8dd1\u4e86,\u624d\u6267\u884c\u6b63\u5e38\u7684\u8c03\u5ea6\u5904\u7406
	{
		OSIntEnter();						//\u8fdb\u5165\u4e2d\u65ad
		OSTimeTick();       				//\u8c03\u7528ucos\u7684\u65f6\u949f\u670d\u52a1\u7a0b\u5e8f               
		OSIntExit();       	 				//\u89e6\u53d1\u4efb\u52a1\u5207\u6362\u8f6f\u4e2d\u65ad
	}
}
#endif
			   
//\u521d\u59cb\u5316\u5ef6\u8fdf\u51fd\u6570
//\u5f53\u4f7f\u7528OS\u7684\u65f6\u5019,\u6b64\u51fd\u6570\u4f1a\u521d\u59cb\u5316OS\u7684\u65f6\u949f\u8282\u62cd
//SYSTICK\u7684\u65f6\u949f\u56fa\u5b9a\u4e3aHCLK\u65f6\u949f\u76841/8
//SYSCLK:\u7cfb\u7edf\u65f6\u949f
void delay_init(u8 SYSCLK)
{
#if SYSTEM_SUPPORT_OS 						//\u5982\u679c\u9700\u8981\u652f\u6301OS.
	u32 reload;
#endif
 	SysTick->CTRL&=~(1<<2);					//SYSTICK\u4f7f\u7528\u5916\u90e8\u65f6\u949f\u6e90	 
	fac_us=SYSCLK/8;						//\u4e0d\u8bba\u662f\u5426\u4f7f\u7528OS,fac_us\u90fd\u9700\u8981\u4f7f\u7528
#if SYSTEM_SUPPORT_OS 						//\u5982\u679c\u9700\u8981\u652f\u6301OS.
	reload=SYSCLK/8;						//\u6bcf\u79d2\u949f\u7684\u8ba1\u6570\u6b21\u6570 \u5355\u4f4d\u4e3aK	   
	reload*=1000000/delay_ostickspersec;	//\u6839\u636edelay_ostickspersec\u8bbe\u5b9a\u6ea2\u51fa\u65f6\u95f4
											//reload\u4e3a24\u4f4d\u5bc4\u5b58\u5668,\u6700\u5927\u503c:16777216,\u572872M\u4e0b,\u7ea6\u54081.86s\u5de6\u53f3	
	fac_ms=1000/delay_ostickspersec;		//\u4ee3\u8868OS\u53ef\u4ee5\u5ef6\u65f6\u7684\u6700\u5c11\u5355\u4f4d	   
	SysTick->CTRL|=1<<1;   					//\u5f00\u542fSYSTICK\u4e2d\u65ad
	SysTick->LOAD=reload; 					//\u6bcf1/delay_ostickspersec\u79d2\u4e2d\u65ad\u4e00\u6b21	
	SysTick->CTRL|=1<<0;   					//\u5f00\u542fSYSTICK    
#else
	fac_ms=(u16)fac_us*1000;				//\u975eOS\u4e0b,\u4ee3\u8868\u6bcf\u4e2ams\u9700\u8981\u7684systick\u65f6\u949f\u6570   
#endif
}								    

#if SYSTEM_SUPPORT_OS 						//\u5982\u679c\u9700\u8981\u652f\u6301OS.
//\u5ef6\u65f6nus
//nus\u4e3a\u8981\u5ef6\u65f6\u7684us\u6570.		    								   
void delay_us(u32 nus)
{		
	u32 ticks;
	u32 told,tnow,tcnt=0;
	u32 reload=SysTick->LOAD;				//LOAD\u7684\u503c	    	 
	ticks=nus*fac_us; 						//\u9700\u8981\u7684\u8282\u62cd\u6570 
	delay_osschedlock();					//\u963b\u6b62OS\u8c03\u5ea6\uff0c\u9632\u6b62\u6253\u65adus\u5ef6\u65f6
	told=SysTick->VAL;        				//\u521a\u8fdb\u5165\u65f6\u7684\u8ba1\u6570\u5668\u503c
	while(1)
	{
		tnow=SysTick->VAL;	
		if(tnow!=told)
		{	    
			if(tnow<told)tcnt+=told-tnow;	//\u8fd9\u91cc\u6ce8\u610f\u4e00\u4e0bSYSTICK\u662f\u4e00\u4e2a\u9012\u51cf\u7684\u8ba1\u6570\u5668\u5c31\u53ef\u4ee5\u4e86.
			else tcnt+=reload-tnow+told;	    
			told=tnow;
			if(tcnt>=ticks)break;			//\u65f6\u95f4\u8d85\u8fc7/\u7b49\u4e8e\u8981\u5ef6\u8fdf\u7684\u65f6\u95f4,\u5219\u9000\u51fa.
		}  
	};
	delay_osschedunlock();					//\u6062\u590dOS\u8c03\u5ea6									    
}
//\u5ef6\u65f6nms
//nms:\u8981\u5ef6\u65f6\u7684ms\u6570
void delay_ms(u16 nms)
{	
	if(delay_osrunning&&delay_osintnesting==0)//\u5982\u679cOS\u5df2\u7ecf\u5728\u8dd1\u4e86,\u5e76\u4e14\u4e0d\u662f\u5728\u4e2d\u65ad\u91cc\u9762(\u4e2d\u65ad\u91cc\u9762\u4e0d\u80fd\u4efb\u52a1\u8c03\u5ea6)	    
	{		 
		if(nms>=fac_ms)						//\u5ef6\u65f6\u7684\u65f6\u95f4\u5927\u4e8eOS\u7684\u6700\u5c11\u65f6\u95f4\u5468\u671f 
		{ 
   			delay_ostimedly(nms/fac_ms);	//OS\u5ef6\u65f6
		}
		nms%=fac_ms;						//OS\u5df2\u7ecf\u65e0\u6cd5\u63d0\u4f9b\u8fd9\u4e48\u5c0f\u7684\u5ef6\u65f6\u4e86,\u91c7\u7528\u666e\u901a\u65b9\u5f0f\u5ef6\u65f6    
	}
	delay_us((u32)(nms*1000));				//\u666e\u901a\u65b9\u5f0f\u5ef6\u65f6  
}
#else //\u4e0d\u7528OS\u65f6
//\u5ef6\u65f6nus
//nus\u4e3a\u8981\u5ef6\u65f6\u7684us\u6570.		    								   
void delay_us(u32 nus)
{		
	u32 temp;	    	 
	SysTick->LOAD=nus*fac_us; 				//\u65f6\u95f4\u52a0\u8f7d	  		 
	SysTick->VAL=0x00;        				//\u6e05\u7a7a\u8ba1\u6570\u5668
	SysTick->CTRL=0x01 ;      				//\u5f00\u59cb\u5012\u6570 	 
	do
	{
		temp=SysTick->CTRL;
	}while((temp&0x01)&&!(temp&(1<<16)));	//\u7b49\u5f85\u65f6\u95f4\u5230\u8fbe   
	SysTick->CTRL=0x00;      	 			//\u5173\u95ed\u8ba1\u6570\u5668
	SysTick->VAL =0X00;       				//\u6e05\u7a7a\u8ba1\u6570\u5668	 
}
//\u5ef6\u65f6nms
//\u6ce8\u610fnms\u7684\u8303\u56f4
//SysTick->LOAD\u4e3a24\u4f4d\u5bc4\u5b58\u5668,\u6240\u4ee5,\u6700\u5927\u5ef6\u65f6\u4e3a:
//nms<=0xffffff*8*1000/SYSCLK
//SYSCLK\u5355\u4f4d\u4e3aHz,nms\u5355\u4f4d\u4e3ams
//\u5bf972M\u6761\u4ef6\u4e0b,nms<=1864 
void delay_ms(u16 nms)
{	 		  	  
	u32 temp;		   
	SysTick->LOAD=(u32)nms*fac_ms;			//\u65f6\u95f4\u52a0\u8f7d(SysTick->LOAD\u4e3a24bit)
	SysTick->VAL =0x00;           			//\u6e05\u7a7a\u8ba1\u6570\u5668
	SysTick->CTRL=0x01 ;          			//\u5f00\u59cb\u5012\u6570  
	do
	{
		temp=SysTick->CTRL;
	}while((temp&0x01)&&!(temp&(1<<16)));	//\u7b49\u5f85\u65f6\u95f4\u5230\u8fbe   
	SysTick->CTRL=0x00;      	 			//\u5173\u95ed\u8ba1\u6570\u5668
	SysTick->VAL =0X00;       				//\u6e05\u7a7a\u8ba1\u6570\u5668	  	    
} 
#endif 




























