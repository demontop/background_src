#ifndef __SYS_H
#define __SYS_H

#include "IKConfig.h"
#include "panpu.h"
#include "core_cm7.h"

typedef uint32_t  u32;
typedef uint16_t u16;
typedef uint8_t  u8;

#define SYSTEM_SUPPORT_OS		0		

#define WRITE(addr,value) *(volatile unsigned long *)(addr) = value
#define READ(addr)        *(volatile unsigned long *)(addr)

#define WRITE16(addr,value) *(volatile short unsigned int *)(addr) = value
#define READ16(addr)        *(volatile short unsigned int *)(addr)

#define WRITE8(addr,value) *(volatile unsigned char  *)(addr) = value
#define READ8(addr)       *(volatile unsigned char  *)(addr)


/////////////////////////////////////////////////////////////////
void Stm32_Clock_Init(u8 PLL); 
void set_vector_table(void);
void enable_itm(void);
     


void WFI_SET(void);		
void WFE_SET(void);		
void SEV_SET(void);		
void INTX_DISABLE(void);
void INTX_ENABLE(void);	
void MSR_MSP(u32 addr);	
u32 SETR0(u32 value);	


#endif











