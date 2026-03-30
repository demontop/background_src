#ifndef __DW_APB_UART_H__
#define __DW_APB_UART_H__


#include "uvm_test_lib.h"
#define DEBUG_LOG 1
#if DEBUG_LOG
//#define LOG_PRINTF(...) uart_printf(hwp_uart2, __VA_ARGS__)
#define LOG_PRINTF printf_test
#else
#define LOG_PRINTF(...)
#endif
//#define REG_UART0_BASE 0x40020000
//#define REG_UART2_BASE 0x40028000

#define REG_UART0_BASE 0x40026000
#define REG_UART2_BASE 0x40028000



//rbr
typedef union
{
    uint32_t val;
    struct
    {
        uint32_t                  rbr_lsb_8bits :  8; 
        uint32_t                 rbr_msb_9thbit :  1; 
        uint32_t                     reserved_0 : 23; 
    } bit_field;
} DW_UART0_RBR;

//thr
typedef union
{
    uint32_t val;
    struct
    {
        uint32_t                  thr_lsb_8bits :  8; 
        uint32_t                 thr_msb_9thbit :  1; 
        uint32_t                     reserved_0 : 23; 
    } bit_field;
} DW_UART0_THR;

//dll
typedef union
{
    uint32_t val;
    struct
    {
        uint32_t              divisor_latch_low :  8; 
        uint32_t                     reserved_0 : 24; 
    } bit_field;
} DW_UART0_DLL;

//dlh
typedef union
{
    uint32_t val;
    struct
    {
        uint32_t             divisor_latch_high :  8; 
        uint32_t                     reserved_0 : 24;
    } bit_field;
} DW_UART0_DLH;

//ier
typedef union
{
    uint32_t val;
    struct
    {
        uint32_t                          erbfi :  1; 
        uint32_t                          etbei :  1; 
        uint32_t                           elsi :  1; 
        uint32_t                          edssi :  1; 
        uint32_t                     reserved_1 :  3; 
        uint32_t                          ptime :  1;
        uint32_t                     reserved_0 : 24;
    } bit_field;
} DW_UART0_IER;

//iir
typedef union
{
    uint32_t val;
    struct
    {
        uint32_t                            iid :  4; 
        uint32_t                     reserved_1 :  2; 
        uint32_t                         fifose :  2; 
        uint32_t                     reserved_0 : 24; 
    } bit_field;
} DW_UART0_IIR;

//fcr
typedef union
{
    uint32_t val;
    struct
    {
        uint32_t                          fifoe :  1; 
        uint32_t                         rfifor :  1; 
        uint32_t                         xfifor :  1; 
        uint32_t                           dmam :  1; 
        uint32_t                            tet :  2; 
        uint32_t                           rcvr :  2; 
        uint32_t                     reserved_0 : 24; 
    } bit_field;
} DW_UART0_FCR;

//lcr
typedef union
{
    uint32_t val;
    struct
    {
        uint32_t                            dls :  2; 
        uint32_t                           stop :  1;
        uint32_t                            pen :  1; 
        uint32_t                            eps :  1;  
        uint32_t                   stick_parity :  1; 
        uint32_t                         break_ :  1;
        uint32_t                           dlab :  1;
        uint32_t                     reserved_0 : 24; 
    } bit_field;
} DW_UART0_LCR;

//mcr
typedef union
{
    uint32_t val;
    struct
    {
        uint32_t                            dtr :  1; 
        uint32_t                            rts :  1; 
        uint32_t                           out1 :  1; 
        uint32_t                           out2 :  1; 
        uint32_t                       loopback :  1; 
        uint32_t                           afce :  1; 
        uint32_t                           sire :  1; 
        uint32_t                     reserved_0 : 25;
    } bit_field;
} DW_UART0_MCR;

//lsr
typedef union
{
    uint32_t val;
    struct
    {
        uint32_t                             dr :  1; 
        uint32_t                             oe :  1; 
        uint32_t                             pe :  1; 
        uint32_t                             fe :  1; 
        uint32_t                             bi :  1; 
        uint32_t                           thre :  1; 
        uint32_t                           temt :  1; 
        uint32_t                            rfe :  1; 
        uint32_t                      addr_rcvd :  1; 
        uint32_t                     reserved_0 : 23; 
    } bit_field;
} DW_UART0_LSR;

//msr
typedef union
{
    uint32_t val;
    struct
    {
        uint32_t                           dcts :  1; 
        uint32_t                           ddsr :  1; 
        uint32_t                           teri :  1; 
        uint32_t                           ddcd :  1; 
        uint32_t                            cts :  1; 
        uint32_t                            dsr :  1; 
        uint32_t                             ri :  1; 
        uint32_t                            dcd :  1; 
        uint32_t                     reserved_0 : 24; 
    } bit_field;
} DW_UART0_MSR;

//scr
typedef union
{
    uint32_t val;
    struct
    {
        uint32_t                     scratchpad :  8; 
        uint32_t                     reserved_0 : 24; 
    } bit_field;
} DW_UART0_SCR;

//far
typedef union
{
    uint32_t val;
    struct
    {
        uint32_t               fifo_access_mode :  1; 
        uint32_t                     reserved_0 : 31; 
    } bit_field;
} DW_UART0_FAR;

//tfr
typedef union
{
    uint32_t val;
    struct
    {
        uint32_t             transmit_fifo_read :  8; 
        uint32_t                     reserved_0 : 24; 
    } bit_field;
} DW_UART0_TFR;

//rfw
typedef union
{
    uint32_t val;
    struct
    {
        uint32_t                           rfwd :  8; 
        uint32_t                           rfpe :  1; 
        uint32_t                           rffe :  1; 
        uint32_t                     reserved_0 : 22; 
    } bit_field;
} DW_UART0_RFW;

//usr
typedef union
{
    uint32_t val;
    struct
    {
        uint32_t                           busy :  1; 
        uint32_t                           tfnf :  1; 
        uint32_t                            tfe :  1; 
        uint32_t                           rfne :  1; 
        uint32_t                            rff :  1; 
        uint32_t                     reserved_0 : 27; 
    } bit_field;
} DW_UART0_USR;

//htx
typedef union
{
    uint32_t val;
    struct
    {
        uint32_t                        halt_tx :  1; 
        uint32_t                     reserved_0 : 31; 
    } bit_field;
} DW_UART0_HTX;

//dlf
typedef union
{
    uint32_t val;
    struct
    {
        uint32_t                            dlf :  4; 		//????????4娄脣??????
        uint32_t                     reserved_0 : 28; 		//????娄脣?28娄脣
    } bit_field;
} DW_UART0_DLF;

//cpr
typedef union
{
    uint32_t val;
    struct
    {
        uint32_t                 apb_data_width :  2; 
        uint32_t                     reserved_2 :  2; 
        uint32_t                      afce_mode :  1; 
        uint32_t                      thre_mode :  1; 
        uint32_t                       sir_mode :  1; 
        uint32_t                    sir_lp_mode :  1; 
        uint32_t                       new_feat :  1; 		//????搂脷?娄脣?????additional_feat,????????????
        uint32_t                    fifo_access :  1;       //missing this bit
        uint32_t                      fifo_stat :  1;
        uint32_t                         shadow :  1; 
        uint32_t        uart_add_encoded_params :  1; 
        uint32_t                      dma_extra :  1;
        uint32_t                     reserved_1 :  2; 
        uint32_t                      fifo_mode :  8; 
        uint32_t                     reserved_0 :  8; 
    } bit_field;
} DW_UART0_CPR;

//ucv
typedef union
{
    uint32_t val;
    struct
    {
        uint32_t         uart_component_version : 32; 
    } bit_field;
} DW_UART0_UCV;

//ctr
typedef union
{
    uint32_t val;
    struct
    {
        uint32_t                  peripheral_id : 32; 
    } bit_field;
} DW_UART0_CTR;

//Registers Mapping to the same address
typedef union
{
    DW_UART0_RBR                   rbr; /*RO   ,Receive Buffer                */
    DW_UART0_THR                   thr; /*RW   ,Transmit Holding              */    //??????WO
    DW_UART0_DLL                   dll; /*RW   ,Divisor Latch Low             */
}DW_UART0_RBR_THR_DLL;
typedef union
{
    DW_UART0_DLH                   dlh; /*RW   ,Divisor Latch High            */
    DW_UART0_IER                   ier; /*RW   ,Interrupt Enable              */
}DW_UART0_DLH_IER;
typedef union
{
    DW_UART0_IIR                   iir; /*RO   ,Interrupt Identity            */
    DW_UART0_FCR                   fcr; /*RW   ,FIFO Control                  */   //??????WO
}DW_UART0_IIR_FCR;

typedef struct
{
    volatile             DW_UART0_RBR_THR_DLL                    rbr_thr_dll; /*  0x0,  NULL, 0x00000000,      union type of rbr_thr_dll*/    //??????RW
    volatile                 DW_UART0_DLH_IER                        dlh_ier; /*  0x4,  NULL, 0x00000000,          union type of dlh_ier*/	 //??????RW
    volatile                 DW_UART0_IIR_FCR                        iir_fcr; /*  0x8,  NULL, 0x00000000,          union type of iir_fcr*/	 //??????WO
    volatile                     DW_UART0_LCR                            lcr; /*  0xc,    RW, 0x00000000,                   Line Control*/
    volatile                     DW_UART0_MCR                            mcr; /* 0x10,    RW, 0x00000000,                  Modem Control*/
    volatile                     DW_UART0_LSR                            lsr; /* 0x14,    RO, 0x00000060,                    Line Status*/
    volatile                     DW_UART0_MSR                            msr; /* 0x18,    RO, 0x00000060,                   Modem Status*/
    volatile                     DW_UART0_SCR                            scr; /* 0x1c,    RW, 0x00000000,                     Scratchpad*/
    volatile                         uint32_t                 reserved_0[20];
    volatile                     DW_UART0_FAR                            far; /* 0x70,    RO, 0x00000000,                    FIFO Access*/    //??????RW
    volatile                     DW_UART0_TFR                            tfr; /* 0x74,    RO, 0x00000000,             Transmit FIFO Read*/
    volatile                     DW_UART0_RFW                            rfw; /* 0x78,    RW, 0x00000000,             Receive FIFO Write*/	 //??????WO
    volatile                     DW_UART0_USR                            usr; /* 0x7c,    RO, 0x00000006,                    UART Status*/
    volatile                         uint32_t                  reserved_1[9];
    volatile                     DW_UART0_HTX                            htx; /* 0xa4,    RW, 0x00000000,                        Halt TX*/
    volatile                         uint32_t                  reserved_2[6];
    volatile                     DW_UART0_DLF                            dlf; /* 0xc0,    RW, 0x00000000,        UART float baud dividor*/
    volatile                         uint32_t                 reserved_3[12];
    volatile                     DW_UART0_CPR                            cpr; /* 0xf4,    RO, 0x?Configuration-dependent,Component Parameter*/
    volatile                     DW_UART0_UCV                            ucv; /* 0xf8,    RO, 0x?,                UART Component Version*/
    volatile                     DW_UART0_CTR                            ctr; /* 0xfc,    RO, 0x44570110,                 Component Type*/
} T_HWP_UART0_T;

#define hwp_uart0 ((T_HWP_UART0_T*)REG_UART0_BASE)
#define hwp_uart2 ((T_HWP_UART0_T*)REG_UART2_BASE)

void uart0_init(void);
void uart0_tx(void);
void uart0Isr(void);

void uart2_init(void);
void uart2_tx(void);
void uart2Isr(void);
void uart_tx_1_byte(T_HWP_UART0_T* uart, uint8_t data);
void uart_puts(T_HWP_UART0_T* uart, const char* str);
void uart_printf(T_HWP_UART0_T* uart, const char* format, ...);

static inline int uart_rx_ready(T_HWP_UART0_T* uart)
{
   return uart->lsr.bit_field.dr;
}

static inline int uart_tx_ready(T_HWP_UART0_T* uart)
{
    return uart->lsr.bit_field.thre;
}

static inline int uart_rx_1_byte(T_HWP_UART0_T* uart)
{
    return uart->rbr_thr_dll.rbr.bit_field.rbr_lsb_8bits;
}




#endif