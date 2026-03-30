#include "dw_apb_uart.h"

volatile unsigned char uart0_thr_empty_flag = 0;
volatile unsigned char uart2_thr_empty_flag = 0;

unsigned char uart0_send_data = 0xaa;
unsigned char uart2_send_data = 0xbb;
//for main end
volatile unsigned char uart0_recv_complete_flag = 0; /* 1:ok 2: fail */
volatile unsigned char uart2_recv_complete_flag = 0; /* 1:ok 2: fail */

extern int putchar(int ch);
void uart0Isr(void)
{
   uint32_t iir_status = 0, recv_data = 0;

   ////printf("into uart0 isr\r\n");
   iir_status = hwp_uart0->iir_fcr.iir.val;
   ////printf("hwp_uart0->iir_fcr.iir.val = 0x%02x\r\n", iir_status);
   if( (iir_status & 0x0c) == 0x0c ){
      ////printf("character tiemout\r\n");
   }
   else if( (iir_status & 0x07) == 0x07 ){
      ////printf("busy detect\r\n");
   }   
   else if( (iir_status & 0x06) == 0x06 ){
      //receiver line status
      ////printf("receiver line status\r\n");
   }
   else if( (iir_status & 0x04) == 0x04 ){
      //read data available
      recv_data = hwp_uart0->rbr_thr_dll.rbr.val;
      ////printf("read data available, read RBR reg: 0x%02x\r\n", recv_data);

      /*
      if(recv_data != uart2_send_data ) //uart2 tx, uart0 rx
        uart0_recv_complete_flag = 2;   //fail
      else
        uart0_recv_complete_flag = 1;   //ok
      */
   }   
   else if( (iir_status & 0x02) == 0x02 ){
      //THR empty
      ////printf("THR empty\r\n");
      uart0_thr_empty_flag = 1;
   }
   else if( (iir_status & 0x01) == 0x01 ){
      ////printf("no intterupt pending\r\n");
   }
   else{
      ////printf("modem status\r\n");
   }
}

void uart0_init(void)
{
#if 1 
  //set the mode of uart0, use lookback mode
  hwp_uart0->mcr.bit_field.loopback = 1;
  ////printf("the value of mcr is : 0x%X\n\n", hwp_uart0->mcr.val);
  
  //sclk=pclk=198M,DLF_SIZE=5, set the divider of baud rate, set the divider equal 1289.0625.
  //baud_rate_select = 9600, baud_rate = 9600, percentage error = 0%
  //handle the baud rate within 2%
  hwp_uart0->lcr.val = 0x80;
  ////printf("LCR is : 0x%X\n", hwp_uart0->lcr.val);
  
  hwp_uart0->dlh_ier.dlh.val = 0x00;//0x01;
  ////printf("DLH is : 0x%X\n", hwp_uart0->dlh_ier.dlh.val);
  hwp_uart0->rbr_thr_dll.dll.val = 0xD;//0x1E;
  ////printf("DLL is : 0x%X\n", hwp_uart0->rbr_thr_dll.dll.val);
  hwp_uart0->dlf.val = 0x9; //0x0F;
  ////printf("DLF is : 0x%X\n", hwp_uart0->dlf.val);

  
  hwp_uart0->lcr.val = 0x00;
  ////printf("LCR is : 0x%X\n\n", hwp_uart0->lcr.val);

  //set the transmit mode of uart, data length is 8,stop bit is 1, no parity
  hwp_uart0->lcr.val = 0x03;
  ////printf("LCR is : 0x%X\n", hwp_uart0->lcr.val);
  
  //no fifo
  hwp_uart0->iir_fcr.fcr.val = 0x07;
  //////printf("fcr is : 0x%X\n\n", hwp_uart0->iir_fcr.fcr.val);
  ////printf("config fcr reg: 0x00\r\n");

  //enable the interrupt you need, enable transmit holding register empty interrupt.
  //hwp_uart0->dlh_ier.ier.val = 0x02;
  hwp_uart0->dlh_ier.ier.bit_field.etbei = 0;
  //enable received data available interrupt
  hwp_uart0->dlh_ier.ier.bit_field.erbfi = 0;
  ////printf("ier is : 0x%X\n",hwp_uart0->dlh_ier.ier.val);

  //close the loopback mode, start to transmit data
  hwp_uart0->mcr.bit_field.loopback = 0;
  LOG_PRINTF("UART2: uart0 init done\n");
  ////printf("the value of mcr is : 0x%X\n\n", hwp_uart0->mcr.val);
#else
  hwp_uart0->mcr.sire = 1;     /* IrDA SIR mode enable */
  hwp_uart0->mcr.afce = 1;     /* auto flow control enable */
  hwp_uart0->mcr.loopback = 1; /* enable */
  hwp_uart0->mcr.out1 = 1;
  hwp_uart0->mcr.out2 = 1;
  ////printf("set MCR reg(0X7C): SIRE=1/AFCE=1/LOOPBACK=1/OUT1=1/OUT2=1\r\n");
  ////printf("get MCR reg: 0x%02x\r\n", hwp_uart0->mcr.val);
  //
  hwp_uart0->lcr.dlab = 1;     /* enable DLL/LPDLL reg R/W */

  //config the baudrate */
  hwp_uart0->dlh_ier.dlh.val = 0x01;
  ////printf("DLH is : 0x%X\n", hwp_uart0->dlh_ier.dlh.val);
  hwp_uart0->rbr_thr_dll.dll.val = 0x1E;
  ////printf("DLL is : 0x%X\n", hwp_uart0->rbr_thr_dll.dll.val);
  hwp_uart0->dlf.val = 0x0F;
  ////printf("DLF is : 0x%X\n", hwp_uart0->dlf.val);

  hwp_uart0->lcr.dlab = 0;     /* disable DLL/LPDLL reg R/W */

  //set the transmit mode of uart, data length is 8,stop bit is 1, no parity
  hwp_uart0->lcr.pen  = 0; /* parity disable */
  hwp_uart0->lcr.stop = 0; /* 1 bit stop */
  hwp_uart0->lcr.dls  = 3; /* data len 8 bit */
  ////printf("set LCR reg(0x03), PEN=0,STOP=0,DLS=3\r\n");
  ////printf("get LCR reg: 0x%02x\r\n", hwp_uart0->lcr.val);

  hwp_uart0->fcr.fifoe = 1; /* enable fifo */
  hwp_uart0->fcr.tet   = 0; /* tx empty trigger */
  ////printf("enable FIFOE, TX_empty_Trigger=0\n");
  ////printf("get FRC reg: 0x%02x\r\n", hwp_uart0->fcr.val);

  //////printf("get TFL reg: 0x%02x\r\n", hwp_uart0->tfl);
  
  //enable the interrupt you need, enable transmit holding register empty interrupt.
  hwp_uart0->dlh_ier.ier.etbei = 1;
  ////printf("ier is : 0x%X\n",hwp_uart0->dlh_ier.ier.val);
  
  hwp_uart0->ire.etbei = 1; /* enable transmit holding reg empty intterupt */
#endif
}


#define UART_LSR_THRE (1 << 5)

void uart0_send_byte(uint8_t data) {
    while (!(hwp_uart0->lsr.val & UART_LSR_THRE)) {
    }
    
    hwp_uart0->rbr_thr_dll.thr.val = data;
}

void uart0_tx(void)
{ 
  uint32_t status;
  ////printf("uart0_tx\n");

  //enable the interrupt you need, enable transmit holding register empty interrupt.
  //hwp_uart0->dlh_ier.ier.bit_field.etbei = 1;
  //enable received data available interrupt
  //hwp_uart0->dlh_ier.ier.bit_field.erbfi = 1;
  //////printf("set IER.etbei = 1, get: 0x%x\n",hwp_uart0->dlh_ier.ier.val);

  //while(hwp_uart0->iir_fcr.iir.val & 0x02 != 0x02);
  uart0_thr_empty_flag = 1; //temp write 1
  while(uart0_thr_empty_flag == 0);
  uart0_thr_empty_flag = 0;


  hwp_uart0->rbr_thr_dll.thr.val = uart0_send_data;

  ////printf("success write: 0x%02x\n", uart0_send_data);

}

void uart2Isr(void)
{
   uint32_t iir_status = 0, recv_data = 0;

   //printf("into uart2 isr\r\n");
   iir_status = hwp_uart2->iir_fcr.iir.val;
   //printf("hwp_uart2->iir_fcr.iir.val = 0x%02x\r\n", iir_status);
   if((iir_status & 0x0c) == 0x0c ){
      //printf("character tiemout\r\n");
   }
   else if( (iir_status & 0x07) == 0x07 ){
      //printf("busy detect\r\n");
   }   
   else if( (iir_status & 0x06) == 0x06 ){
      //receiver line status
      //printf("receiver line status\r\n");
   }
   else if( (iir_status & 0x04) == 0x04 ){
      //read data available
      recv_data = hwp_uart2->rbr_thr_dll.rbr.val;
      //printf("read data available, read RBR reg: 0x%02x\r\n", recv_data);
      if(recv_data != uart0_send_data ) //uart0 tx, uart2 rx
        uart2_recv_complete_flag = 2; //fail
      else
        uart2_recv_complete_flag = 1; //ok
   }   
   else if( (iir_status & 0x02) == 0x02 ){
      //THR empty
      //printf("THR empty\r\n");
      uart2_thr_empty_flag = 1;
   }
   else if( (iir_status & 0x01) == 0x01 ){
      //printf("no intterupt pending\r\n");
   }
   else{
      //printf("modem status\r\n");
   }
}

void uart2_init(void)
{
  //set the mode of uart0, use lookback mode
  hwp_uart2->mcr.bit_field.loopback = 1;
  //printf("the value of mcr is: 0x%X\n\n", hwp_uart2->mcr.val);
  
  //sclk=pclk=198M,DLF_SIZE=5, set theL divider of baud rate, set the divider equal 1289.0625.
  //baud_rate_select = 9600, baud_rate = 9600, percentage error = 0%
  //handle the baud rate within 2%
  hwp_uart2->lcr.val = 0x80;
  //printf("LCR is: 0x%X\n", hwp_uart2->lcr.val);
  
  hwp_uart2->dlh_ier.dlh.val = 0x00;//0x01;
  //printf("DLH is: 0x%X\n", hwp_uart2->dlh_ier.dlh.val);
  hwp_uart2->rbr_thr_dll.dll.val = 0x0D;//0x1E;
  //printf("DLL is: 0x%X\n", hwp_uart2->rbr_thr_dll.dll.val);
  //hwp_uart2->dlf.val = 0x9;//0x0F;
  hwp_uart2->dlf.val = 0x0;//0x0F;
  //printf("DLF is: 0x%X\n", hwp_uart2->dlf.val);

  
  hwp_uart2->lcr.val = 0x00;
  //printf("LCR is: 0x%X\n\n", hwp_uart2->lcr.val);

  //set the transmit mode of uart, data length is 8,stop bit is 1, no parity
  hwp_uart2->lcr.val = 0x03;
  //printf("LCR is: 0x%X\n", hwp_uart2->lcr.val);
  
  //no fifo
  hwp_uart2->iir_fcr.fcr.val = 0x07;
  //printf("fcr is: 0x%X\n\n", hwp_uart2->iir_fcr.fcr.val);
  
  //enable the interrupt you need, enable transmit holding register empty interrupt.
  //hwp_uart2->dlh_ier.ier.val = 0x02;
  hwp_uart2->dlh_ier.ier.bit_field.etbei = 0;
  //enable received data available interrupt
  hwp_uart2->dlh_ier.ier.bit_field.erbfi = 0;
  //printf("ier is: 0x%X\n",hwp_uart2->dlh_ier.ier.val);

  //close the loopback mode, start to transmit data
  hwp_uart2->mcr.bit_field.loopback = 0;
  LOG_PRINTF("UART2: uart2 init done\n");
  //printf("the value of mcr is: 0x%X\n\n", hwp_uart2->mcr.val);
}

void uart2_tx(void)
{
  uint32_t status = 0;
  //printf("uart2_tx\n");

  //enable the interrupt you need, enable transmit holding register empty interrupt.
  //hwp_uart2->dlh_ier.ier.bit_field.etbei = 1;
  //enable received data available interrupt
  //hwp_uart0->dlh_ier.ier.bit_field.erbfi = 1;
  ////printf("set IER.etbei = 1, get: 0x%x\n",hwp_uart2->dlh_ier.ier.val);

  //while(hwp_uart2->iir_fcr.iir.val & 0x02 != 0x02);
  while(uart2_thr_empty_flag == 0);
  uart2_thr_empty_flag = 0;

  hwp_uart2->rbr_thr_dll.thr.val = uart2_send_data;
  //printf("success write: 0x%02x\n", uart2_send_data);

#if 0
  //while(hwp_uart2->iir_fcr.iir.val & 0x02 != 0x02);
  while(uart2_thr_empty_flag == 0);
  uart2_thr_empty_flag = 0;
  hwp_uart2->rbr_thr_dll.thr.val = 0x66;
  //printf("success write 0x66\n");
 #endif

  //clear thr empty interrupt by reading iir register
  //status = hwp_uart2->iir_fcr.iir.val;
  ////printf("status = 0x%x\n", status);
}

void uart_tx_1_byte(T_HWP_UART0_T* uart, uint8_t data)
{
    while(!uart_tx_ready(uart)) {
    }
    uart->rbr_thr_dll.thr.bit_field.thr_lsb_8bits = data;
}

// void uart_puts(T_HWP_UART0_T* uart, const char* str)
// {
//     while(*str) {
//         uart_tx_1_byte(uart, *str);
//         str++;
//     }
// }

void uart_printf(T_HWP_UART0_T* uart, const char* format, ...)
{
    va_list args;
    va_start(args, format);

    char hex_chars[] = "0123456789ABCDEF";

    while (*format != '\0') {
        if (*format == '%') {
            format++;
            switch (*format) {
                case 'd': {
                    int32_t value = va_arg(args, int32_t);
                    char buffer[12];
                    int8_t i = 0;
                    uint32_t abs_val;

                    if (value < 0) {
                        // uart_tx_1_byte(uart, ' ');
                        // putchar('-');
                        abs_val = (uint32_t)(-value);
                    } else {
                        abs_val = (uint32_t)value;
                    }

                    do {
                        buffer[i++] = '0' + (abs_val % 10);
                        abs_val /= 10;
                    } while (abs_val > 0 && i < 11);

                    while (i > 0) {
                        uart_tx_1_byte(uart, buffer[--i]);
                        putchar(buffer[--i]);
                    }
                    break;
                }

                case 'x': {
                    uint32_t value = va_arg(args, uint32_t);

                    for (int8_t i = 7; i >= 0; i--) {
                        uint8_t nibble = (value >> (i * 4)) & 0x0F;
                        uart_tx_1_byte(uart, hex_chars[nibble]);
                        putchar(hex_chars[nibble]);
                    }
                    break;
                }

                default:
                    uart_tx_1_byte(uart, '%');
                    putchar('%');
                    uart_tx_1_byte(uart, *format);
                    putchar(*format);
                    break;
            }
        } else {
            uart_tx_1_byte(uart, *format);
            putchar(*format);
        }
        format++;
    }

    va_end(args);
}
