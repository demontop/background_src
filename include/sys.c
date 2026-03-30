#include "sys.h"
void MY_NVIC_SetVectorTable(u32 NVIC_VectTab, u32 Offset)	 
{ 	   	 
  u32 vector_addr = NVIC_VectTab + Offset;
  SCB->VTOR = vector_addr & 0xFFFFFF80;
}

void set_vector_table(void)
{
#ifdef  VECT_TAB_RAM
	MY_NVIC_SetVectorTable(0x3ff80000, 0x0);
#endif

#ifdef  VECT_TAB_SYS
	MY_NVIC_SetVectorTable(0xff00000,0x0);
#endif

#ifdef  VECT_TAB_FLASH
	MY_NVIC_SetVectorTable(0x10000000,0x0);
#endif
}

void enable_itm(void){
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    // Initialise ITM registers
    ITM->LAR = 0xC5ACCE55UL;
    // Initialise ITM registers
    ITM->TCR =  (0x1<< ITM_TCR_TraceBusID_Pos)  // Trace ID
      | ITM_TCR_SYNCENA_Msk       // Sync pulse
      | (0x01 << ITM_TCR_GTSFREQ_Pos)     // global TS
      | ITM_TCR_DWTENA_Msk        // hardware
      | ITM_TCR_ITMENA_Msk;       // set the trace control register, enable ITM

    ITM->TER = 1 << 0;

}


void WFI_SET(void)
{
	__ASM volatile("wfi");
}
void WFE_SET(void)
{
	__ASM volatile("wfe");
}
void INTX_DISABLE(void)
{
	__ASM volatile("cpsid i");
}
void INTX_ENABLE(void)
{
	__ASM volatile("cpsie i");
}

void SEV_SET(void)
{
	__ASM volatile("sev");
}

void MSR_MSP(u32 addr)
{
    __ASM ("MSR MSP, r0");			//set Main Stack value
    __ASM ("BX r14");
}


void Stm32_Clock_Init(u8 PLL)
{
 // /* Set HSION bit */
 // RCC->CR |= RCC_CR_HSION;

 // /* Reset CFGR register */
 // RCC->CFGR = 0x00000000;

 // /* Reset HSEON, HSECSSON, CSION, HSI48ON, CSIKERON, PLL1ON, PLL2ON and PLL3ON bits */
 // RCC->CR &= 0xEAF6ED7FU;

 // RCC->CFGR = 0x3 << 0; //choose pll
 //   
 //   
  set_vector_table();
  enable_itm();
//SCB_EnableICache();  // enable I-Cache
// SCB_EnableDCache();  // enable D-Cache
 //   

}

//__asm u32 SETR0(u32 value)
u32 SETR0(u32 value)
{
	__asm ("BX LR");
}




