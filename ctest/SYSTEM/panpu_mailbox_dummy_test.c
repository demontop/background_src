#include "dw_apb_uart.h"                                                                                                                                                                                       
#include "uvm_test_lib.h"
#ifdef __cplusplus
  #define   __I     volatile             /*!< Defines 'read only' permissions                 */
#else
  #define   __I     volatile const       /*!< Defines 'read only' permissions                 */
#endif
#define     __O     volatile             /*!< Defines 'write only' permissions                */
#define     __IO    volatile             /*!< Defines 'read / write' permissions              */

//typedef struct
//{
//  __I  unsigned int CPUID;                   /*!< Offset: 0x000 (R/ )  CPUID Base Register                                   */
//  __IO unsigned int ICSR;                    /*!< Offset: 0x004 (R/W)  Interrupt Control and State Register                  */
//  __IO unsigned int VTOR;                    /*!< Offset: 0x008 (R/W)  Vector Table Offset Register                          */
//  __IO unsigned int AIRCR;                   /*!< Offset: 0x00C (R/W)  Application Interrupt and Reset Control Register      */
//  __IO unsigned int SCR;                     /*!< Offset: 0x010 (R/W)  System Control Register                               */
//  __IO unsigned int CCR;                     /*!< Offset: 0x014 (R/W)  Configuration Control Register                        */
//  __IO unsigned char  SHPR[12];                /*!< Offset: 0x018 (R/W)  System Handlers Priority Registers (4-7, 8-11, 12-15) */
//  __IO unsigned int SHCSR;                   /*!< Offset: 0x024 (R/W)  System Handler Control and State Register             */
//  __IO unsigned int CFSR;                    /*!< Offset: 0x028 (R/W)  Configurable Fault Status Register                    */
//  __IO unsigned int HFSR;                    /*!< Offset: 0x02C (R/W)  HardFault Status Register                             */
//  __IO unsigned int DFSR;                    /*!< Offset: 0x030 (R/W)  Debug Fault Status Register                           */
//  __IO unsigned int MMFAR;                   /*!< Offset: 0x034 (R/W)  MemManage Fault Address Register                      */
//  __IO unsigned int BFAR;                    /*!< Offset: 0x038 (R/W)  BusFault Address Register                             */
//  __IO unsigned int AFSR;                    /*!< Offset: 0x03C (R/W)  Auxiliary Fault Status Register                       */
//  __I  unsigned int ID_PFR[2];               /*!< Offset: 0x040 (R/ )  Processor Feature Register                            */
//  __I  unsigned int ID_DFR;                  /*!< Offset: 0x048 (R/ )  Debug Feature Register                                */
//  __I  unsigned int ID_AFR;                  /*!< Offset: 0x04C (R/ )  Auxiliary Feature Register                            */
//  __I  unsigned int ID_MFR[4];               /*!< Offset: 0x050 (R/ )  Memory Model Feature Register                         */
//  __I  unsigned int ID_ISAR[5];              /*!< Offset: 0x060 (R/ )  Instruction Set Attributes Register                   */
//       unsigned int RESERVED0[1];
//  __I  unsigned int CLIDR;                   /*!< Offset: 0x078 (R/ )  Cache Level ID register                               */
//  __I  unsigned int CTR;                     /*!< Offset: 0x07C (R/ )  Cache Type register                                   */
//  __I  unsigned int CCSIDR;                  /*!< Offset: 0x080 (R/ )  Cache Size ID Register                                */
//  __IO unsigned int CSSELR;                  /*!< Offset: 0x084 (R/W)  Cache Size Selection Register                         */
//  __IO unsigned int CPACR;                   /*!< Offset: 0x088 (R/W)  Coprocessor Access Control Register                   */
//       unsigned int RESERVED3[93];
//  __O  unsigned int STIR;                    /*!< Offset: 0x200 ( /W)  Software Triggered Interrupt Register                 */
//       unsigned int RESERVED4[15];
//  __I  unsigned int MVFR0;                   /*!< Offset: 0x240 (R/ )  Media and VFP Feature Register 0                      */
//  __I  unsigned int MVFR1;                   /*!< Offset: 0x244 (R/ )  Media and VFP Feature Register 1                      */
//  __I  unsigned int MVFR2;                   /*!< Offset: 0x248 (R/ )  Media and VFP Feature Register 1                      */
//       unsigned int RESERVED5[1];
//  __O  unsigned int ICIALLU;                 /*!< Offset: 0x250 ( /W)  I-Cache Invalidate All to PoU                         */
//       unsigned int RESERVED6[1];
//  __O  unsigned int ICIMVAU;                 /*!< Offset: 0x258 ( /W)  I-Cache Invalidate by MVA to PoU                      */
//  __O  unsigned int DCIMVAU;                 /*!< Offset: 0x25C ( /W)  D-Cache Invalidate by MVA to PoC                      */
//  __O  unsigned int DCISW;                   /*!< Offset: 0x260 ( /W)  D-Cache Invalidate by Set-way                         */
//  __O  unsigned int DCCMVAU;                 /*!< Offset: 0x264 ( /W)  D-Cache Clean by MVA to PoU                           */
//  __O  unsigned int DCCMVAC;                 /*!< Offset: 0x268 ( /W)  D-Cache Clean by MVA to PoC                           */
//  __O  unsigned int DCCSW;                   /*!< Offset: 0x26C ( /W)  D-Cache Clean by Set-way                              */
//  __O  unsigned int DCCIMVAC;                /*!< Offset: 0x270 ( /W)  D-Cache Clean and Invalidate by MVA to PoC            */
//  __O  unsigned int DCCISW;                  /*!< Offset: 0x274 ( /W)  D-Cache Clean and Invalidate by Set-way               */
//       unsigned int RESERVED7[6];
//  __IO unsigned int ITCMCR;                  /*!< Offset: 0x290 (R/W)  Instruction Tightly-Coupled Memory Control Register   */
//  __IO unsigned int DTCMCR;                  /*!< Offset: 0x294 (R/W)  Data Tightly-Coupled Memory Control Registers         */
//  __IO unsigned int AHBPCR;                  /*!< Offset: 0x298 (R/W)  AHBP Control Register                                 */
//  __IO unsigned int CACR;                    /*!< Offset: 0x29C (R/W)  L1 Cache Control Register                             */
//  __IO unsigned int AHBSCR;                  /*!< Offset: 0x2A0 (R/W)  AHB Slave Control Register                            */
//       unsigned int RESERVED8[1];
//  __IO unsigned int ABFSR;                   /*!< Offset: 0x2A8 (R/W)  Auxiliary Bus Fault Status Register                   */
//} SCB_Type;


#define UART_CFG1_DOWN        *((int *) (0x40026000))
#define UART_CFG2_DOWN        *((int *) (0x40028000))

#define APPLICATION_START_ADDR 0x3ff80000


/* Memory mapping of Cortex-M4 Hardware */
#define SCS_BASE            (0xE000E000UL)                            /*!< System Control Space Base Address  */
#define SCB_BASE            (SCS_BASE +  0x0D00UL)                    /*!< System Control Block Base Address */
#define SCB                 ((SCB_Type       *)     SCB_BASE      )   /*!< SCB configuration struct           */

void SystemInit(){}  

/**
 * @brief Set vector table to application address
 */
static void bootloader_set_application_vector_table(void) {
  SCB->VTOR = APPLICATION_START_ADDR;
}

/**
 * @brief Jump to application
 */
static void bootloader_jump_to_application(void) {
  unsigned int app_stack_ptr = *((unsigned int *)APPLICATION_START_ADDR);
  unsigned int app_reset_vector = *((unsigned int *)(APPLICATION_START_ADDR + 4));

  /* Function pointer for application reset handler */
  void (*app_reset_handler)(void) = (void (*)(void))(app_reset_vector);

  /* Set vector table to application */
  bootloader_set_application_vector_table();

  /* Jump to application */
  app_reset_handler();
}

int main()
{
    u16 i=0, err_cnt=0;
    u32 tmp;
    Stm32_Clock_Init(9);
//    printf_test("This is a mailbox dummy test \n");	

    uart0_init();
    uart0_tx();

//    printf_test("bootloader_jump_to_application \n");	
    bootloader_jump_to_application();
//    printf_test("bootloader_jump_to_application done\n");	

  if(err_cnt != 0) uvm_error_index(err_cnt);

  uvm_exit_test();
  while(1);
}

