#include "dw_apb_uart.h"                                                                                                                                                                                       
#include "uvm_test_lib.h"
#include <stdint.h>
#include "systick_lib.h"
//#include "comm.h"

#define UART_CFG1_DOWN        *((int *) (0x40026000))
#define UART_CFG2_DOWN        *((int *) (0x40028000))

/* Memory mapping of Cortex-M4 Hardware */
#define SCS_BASE            (0xE000E000UL)                            /*!< System Control Space Base Address  */
#define SCB_BASE            (SCS_BASE +  0x0D00UL)                    /*!< System Control Block Base Address */
#define SCB                 ((SCB_Type       *)     SCB_BASE      )   /*!< SCB configuration struct           */


void SystemInit(){}  
#define QSPI_IP6514E_BASE  0x400c0000UL

#define QSPI_CR            (*(volatile unsigned int*)(QSPI_IP6514E_BASE + 0x00))
#define QSPI_DEV_READ_INSTR (*(volatile unsigned int*)(QSPI_IP6514E_BASE + 0x04))
#define QSPI_REMAP_ADDR_REG   (*(volatile unsigned int*)(QSPI_IP6514E_BASE + 0x24))
#define QSPI_MODE_REG      (*(volatile unsigned int*)(QSPI_IP6514E_BASE + 0x28))
#define QSPI_STIG_CMD_CTRL (*(volatile unsigned int*)(QSPI_IP6514E_BASE + 0x90))
#define QSPI_STIG_ADDR     (*(volatile unsigned int*)(QSPI_IP6514E_BASE + 0x94))
#define QSPI_STIG_RD_DATA_L (*(volatile unsigned int*)(QSPI_IP6514E_BASE + 0xA0))
#define QSPI_STIG_RD_DATA_U (*(volatile unsigned int*)(QSPI_IP6514E_BASE + 0xA4))

#define XT25_CMD_READ_ID   0x9F
#define XT25_CMD_READ_DATA 0x03

#define QSPI_BD_DIVISOR    0x03
#define XT25_FLASH_AHB_MAP 0x10000000

#define XT25_ID            0x18400B
#define NORMAL_READ        0x3 
//#define FAST_READ          0x60222eb
#define FAST_READ          0x41220eb
#define ITCM_DEST_ADDR ((u8*)0x40160000)
#define APPLICATION_START_ADDR 0

#define FIRMWARE_MAX_SIZE (128 * 1024)

#define GPIO_PORTA 0x40030000
#define GPIO_SWPORTA_DR  (*(u32 *)(GPIO_PORTA + 0x0))
#define GPIO_SWPORTA_DDR (*(u32 *)(GPIO_PORTA + 0x4))
#define GPIO_SWPORTA_CTL (*(u32 *)(GPIO_PORTA + 0x8))

#define SIGNAL_ADDR 0x3ff85000
#define GPIOA_READ(pin) (GPIO_SWPORTA_DR >> pin) & 1
#define GPIOA_WRITE(pin, val) do { \
    if (val) { \
        GPIO_SWPORTA_DR |= (1 << (pin)); /* Set pin high */\
    } else { \
        GPIO_SWPORTA_DR &= ~(1 << (pin)); /* Set pin low */\
    } \
} while(0)

void delay_us1(unsigned int us) {
    for (unsigned int i = 0; i < us * 10; i++) {
        __asm__("nop");
    }
}

void qspi_ip6514e_init(unsigned int read_mode) {
    QSPI_CR &= ~(1 << 0);
    //delay_us1(1);

    //QSPI_REMAP_ADDR_REG = XT25_FLASH_AHB_MAP;
    QSPI_CR &= ~(0xF << 19);
    QSPI_CR |= (QSPI_BD_DIVISOR << 19);

    QSPI_DEV_READ_INSTR = read_mode;
    QSPI_MODE_REG = (QSPI_MODE_REG & 0xFFFFFF00U) | 0Xa0;

    QSPI_CR |= (1 << 7) | (1 << 0); 
    //delay_us1(1);
    LOG_PRINTF("  qspi_ip6514e_init out \n");	
}

unsigned int xt25_read_id(void) {
    unsigned int id = 0;
    LOG_PRINTF("  xt25_read_id in \n");	
    QSPI_STIG_CMD_CTRL = 0x00000000;
    QSPI_STIG_CMD_CTRL = (XT25_CMD_READ_ID << 24) | (1 << 23) | (2 << 20) | (1 << 0);

    while ((QSPI_STIG_CMD_CTRL & (1 << 1)));
    id = QSPI_STIG_RD_DATA_L & 0x00FFFFFF;
  
    LOG_PRINTF("  xt25_read_id out \n");

    return id;
}

unsigned char xt25_read_data(unsigned int flash_addr, unsigned char *buf) {
    LOG_PRINTF("xt25_read_data in\n");
    volatile unsigned char *ahb_head_addr = (volatile unsigned char*)(XT25_FLASH_AHB_MAP + flash_addr);
    volatile unsigned char *ahb_body_addr = (volatile unsigned char*)(XT25_FLASH_AHB_MAP + flash_addr + 4);
    uint32_t firmware_size = *((u32 *)ahb_head_addr);

    LOG_PRINTF("firmware_size = %d\n", firmware_size);	
    for (unsigned int i = 0; i < firmware_size; i++) {
        buf[i] = ahb_body_addr[i];
    }
    LOG_PRINTF("xt25_read_data out\n");	
    return 0;
}

/**
 * @brief Set vector table to application address
 */
static void bootloader_set_application_vector_table(void) {
  SCB->VTOR = (uint32_t)APPLICATION_START_ADDR;
}

/**
 * @brief Jump to application
 */
void systick_deinit(void);
static void bootloader_jump_to_application(void) {
  systick_deinit();
  //unsigned int app_stack_ptr = *((unsigned int *)APPLICATION_START_ADDR);
  unsigned int app_reset_vector = *((unsigned int *)(APPLICATION_START_ADDR + 4));

  /* Function pointer for application reset handler */
  void (*app_reset_handler)(void) = (void (*)(void))(app_reset_vector);

  /* Set vector table to application */
  bootloader_set_application_vector_table();

  /* Jump to application */
  app_reset_handler();
}

int receive_firmware_to_itcm(void);
void enter_debug_mode(void);

void gpio_init(void)
{
    GPIO_SWPORTA_DDR = 1 << 2;    //set pa2 output mode, others are input mode
    GPIO_SWPORTA_CTL &= ~(1 << 0 | 1 << 1 | 1 << 2);    //set pa0, pa1 and pa2 sw control
    GPIOA_WRITE(2, 1);                          //set pa2 high, it means gpio init ok

    LOG_PRINTF("UART2: gpio init done\n");
}

void systick_init(void)
{
    uint32_t prioritygroup = 0x00;

    NVIC->ICER[0] = 0xFFFFFFFF;
    NVIC->ICPR[0] = 0xFFFFFFFF;
    NVIC_SetPriorityGrouping(3);
    SysTick_Config(25000); 
    prioritygroup = NVIC_GetPriorityGrouping();
    NVIC_SetPriority(SysTick_IRQn, NVIC_EncodePriority(prioritygroup, 0, 0));

    LOG_PRINTF("UART2: systick init done\n");
}

void systick_deinit(void)
{
    SysTick->CTRL = 0;
    SysTick->VAL = 0;
    SysTick->LOAD = 0;
    
    NVIC_DisableIRQ(SysTick_IRQn);
    NVIC_ClearPendingIRQ(SysTick_IRQn);
  
    LOG_PRINTF("SysTick deinit done\n");
}

#define DEBUG_CMD_READ_REGISTER         'R'
#define DEBUG_CMD_WRITE_REGISTER        'W'

// #define DEBUG_CMD_QSPI_FLASH_BIN_DUMP   'Q'
// #define DEBUG_CMD_UART_BIN_DUMP         'B'

#define DEBUG_CMD_ITCM_FLASH_DUMP       'F'
#define DEBUG_CMD_ITCM_UART_DUMP        'U'

#define DEBUG_CMD_JUMP_TO_APP        'J'

#define DEBUG_CMD_HELP                  'H'
#define DEBUG_CMD_EXIT                  'X'

#define DTEST_PASS                        0
#define DTEST_FAIL                        1

typedef struct {
    uint8_t debug_mode_active;
    uint32_t error_count;
    char last_command;
} debug_state_t;

static debug_state_t debug_state = {0, 0, 0};

void dump_memory_raw(uint32_t *addr, uint32_t size, const char* desc) {
    volatile uint8_t* ptr = (volatile uint8_t*)addr;
    
    uart_printf(hwp_uart1, "\n%s: ", desc);
    
    for (uint32_t i = 0; i < size; i++) {
        uart_printf(hwp_uart1, "%x ", ptr[i]);
    }
    
    uart_printf(hwp_uart1, "\n");
}
/*
uint8_t debug_flash_bin_dump(void) {
    uart_printf(hwp_uart1, "=== Flash Binary Dump ===\n");
    
    #define SECOND_STAGE_FLASH_ADDR 0x10000000
    volatile unsigned char *ahb_head_addr = (volatile unsigned char*)(SECOND_STAGE_FLASH_ADDR);
    volatile unsigned char *ahb_body_addr = (volatile unsigned char*)(SECOND_STAGE_FLASH_ADDR + 4);
    uint32_t firmware_size = *((u32 *)ahb_head_addr);
    
    dump_memory_raw(ahb_body_addr, firmware_size, "Flash Binary Content");
    
    return DTEST_PASS;
}

uint8_t debug_uart_bin_dump(void) {
    uart_printf(hwp_uart1, "=== UART Binary Echo Test ===\nEnter the number of bytes to echo\n");
    
    char size_str[16];
    uint32_t size_index = 0;
    uint32_t total_size = 0;
    
    while (size_index < sizeof(size_str) - 1) {
        if (uart_rx_ready(hwp_uart1)) {
            char c = uart_rx_1_byte(hwp_uart1);

            if (c == '\r' || c == '\n') {
                break;
            }
            
            size_str[size_index++] = c;
        }
    }
    size_str[size_index] = '\0';
    
    for (uint32_t i = 0; i < size_index; i++) {
        if (size_str[i] >= '0' && size_str[i] <= '9') {
            total_size = total_size * 10 + (size_str[i] - '0');
        }
    }
    
    if (total_size <= 0) {
        uart_printf(hwp_uart1, "\nInvalid size\n");
        return DTEST_FAIL;
    } else {
        uart_printf(hwp_uart1, "\nEchoing %d bytes from UART0 to UART2...\n", total_size);
    }
    
    uint32_t received = 0;
    
    while (received < total_size) {
        if (uart_rx_ready(hwp_uart0)) {
            uint8_t data = uart_rx_1_byte(hwp_uart0);
            received++;
            
            uart_tx_1_byte(hwp_uart1, data);
        }
    }
    
    return DTEST_PASS;
}
*/
void debug_show_help(void) {
    uart_printf(hwp_uart1, "Debug Commands:\n");
    uart_printf(hwp_uart1, "  W - Write register Test\n");
    uart_printf(hwp_uart1, "  R - Read register Test\n");
    
    uart_printf(hwp_uart1, "  U - UART Test\n");
    uart_printf(hwp_uart1, "  F - Flash Test\n");

    uart_printf(hwp_uart1, "  H - This help message\n");
    uart_printf(hwp_uart1, "  J - Jump to app Test\n");
    uart_printf(hwp_uart1, "  X - Exit Debug Mode\n");
    uart_printf(hwp_uart1, "\n");
}

uint32_t simple_hex_parse(const char* str) {
    uint32_t result = 0;
    
    while (*str) {
        char c = *str;
        result <<= 4;
        
        if (c >= '0' && c <= '9') {
            result |= (c - '0');
        } else if (c >= 'A' && c <= 'F') {
            result |= (c - 'A' + 10);
        } else if (c >= 'a' && c <= 'f') {
            result |= (c - 'a' + 10);
        }
        
        str++;
    }
    
    return result;
}

uint8_t debug_write_register_simple(void) {
    uart_printf(hwp_uart1, "Write Register Test\nFormat: <address> <value>\nExample: 40020000 12345678");
    
    char input_buffer[64];
    uint32_t input_index = 0;
    
    while (input_index < sizeof(input_buffer) - 1) {
        if (uart_rx_ready(hwp_uart0)) {
            char c = uart_rx_1_byte(hwp_uart0);
            
            if (c == '\r' || c == '\n') {
                break;
            }
            
            input_buffer[input_index++] = c;
        }
    }
    input_buffer[input_index] = '\0';

    char* addr_str = input_buffer;
    char* value_str = NULL;

    for (uint32_t i = 0; i < input_index; i++) {
        if (input_buffer[i] == ' ') {
            input_buffer[i] = '\0';
            value_str = &input_buffer[i + 1];
            break;
        }
    }
    
    if (value_str == NULL) {
        uart_printf(hwp_uart1, "\nError: Invalid format. Use: <hex address> <hex value>\n");
        return DTEST_FAIL;
    }
    
    uint32_t address = simple_hex_parse(addr_str);
    uint32_t value = simple_hex_parse(value_str);
    
    uart_printf(hwp_uart1, "\nWriting 0x%x to address 0x%x\n", value, address);
    
    volatile uint32_t* reg_ptr = (volatile uint32_t*)address;
    *reg_ptr = value;
}

uint8_t debug_read_register_simple(void) {
    uart_printf(hwp_uart1, "Read Register Test\nFormat: <address>\nExample: 40026000\n");

    char input_buffer[32];
    uint32_t input_index = 0;
    
    while (input_index < sizeof(input_buffer) - 1) {
        if (uart_rx_ready(hwp_uart1)) {
            char c = uart_rx_1_byte(hwp_uart1);
            uart_tx_1_byte(hwp_uart1, c);
            
            if (c == '\r' || c == '\n') {
                break;
            }
            
            input_buffer[input_index++] = c;
        }
    }
    input_buffer[input_index] = '\0';
    
    uint32_t address = simple_hex_parse(input_buffer);
    
    uart_printf(hwp_uart1, "\nReading from address 0x%x\n", address);
    
    volatile uint32_t* reg_ptr = (volatile uint32_t*)address;
    uint32_t value = *reg_ptr;
    
    uart_printf(hwp_uart1, "Register value: 0x%x\n", value);
    
    return DTEST_PASS;
}

uint8_t debug_itcm_flash_dump(void) {
    uart_printf(hwp_uart1, "=== ITCM Flash Binary Dump ===\n");
    volatile uint8_t* itcm_ptr = (volatile uint8_t*)ITCM_DEST_ADDR;

    volatile unsigned char *ahb_head_addr = (volatile unsigned char*)(XT25_FLASH_AHB_MAP );
    volatile unsigned char *ahb_body_addr = (volatile unsigned char*)(XT25_FLASH_AHB_MAP + 4);
    uint32_t firmware_size = *((u32 *)ahb_head_addr);

    uart_printf(hwp_uart1, "firmware_size = %d\n", firmware_size);	
    for (unsigned int i = 0; i < firmware_size; i++) {
        itcm_ptr[i] = ahb_body_addr[i];
    }
    
    dump_memory_raw(itcm_ptr, firmware_size, "ITCM Flash Binary Copy");
    
    return DTEST_PASS;
}

uint8_t debug_itcm_uart_dump(void) {
    uart_printf(hwp_uart1, "=== ITCM UART Binary Dump ===\n");
    
    char size_str[16];
    uint32_t size_index = 0;
    uint32_t total_size = 0;
    volatile uint8_t* itcm_ptr = (volatile uint8_t*)ITCM_DEST_ADDR;

    while (size_index < sizeof(size_str) - 1) {
        if (uart_rx_ready(hwp_uart1)) {
            char c = uart_rx_1_byte(hwp_uart1);

            if (c == '\r' || c == '\n') {
                break;
            }
            
            size_str[size_index++] = c;
        }
    }
    size_str[size_index] = '\0';
    
    for (uint32_t i = 0; i < size_index; i++) {
        if (size_str[i] >= '0' && size_str[i] <= '9') {
            total_size = total_size * 10 + (size_str[i] - '0');
        }
    }
    
    if (total_size <= 0) {
        uart_printf(hwp_uart1, "\nInvalid size\n");
        return DTEST_FAIL;
    } else {
        uart_printf(hwp_uart1, "Waiting for %d bytes via UART0 to store in ITCM...\n", total_size);
    }
    
    uint32_t rx_count = 0;
    
    while (rx_count < total_size) {
        while(!uart_rx_ready(hwp_uart0)) {
        }

        uint8_t data = uart_rx_1_byte(hwp_uart0);

        itcm_ptr[rx_count] = data;
        rx_count++;
        if (rx_count % 25 == 0) {
            uart_printf(hwp_uart1, "Received %d/%d bytes\n", rx_count, total_size);
        }

    }
    dump_memory_raw(itcm_ptr, total_size, "ITCM UART Binary Copy");

    return DTEST_PASS;
}

void enter_debug_mode(void) {
    debug_state.debug_mode_active = 1;
    debug_state.error_count = 0;
    
    uart_printf(hwp_uart1, "=== DEBUG MODE ACTIVATED ===\n");
    
    debug_show_help();
    
    while (debug_state.debug_mode_active) {
        uint8_t command = 0;
        
        if (uart_rx_ready(hwp_uart1)) {
            command = uart_rx_1_byte(hwp_uart1);
            debug_state.last_command = command;
            
            uart_tx_1_byte(hwp_uart1, command);
            uart_printf(hwp_uart1, "\n");
            
            uint8_t test_result = DTEST_PASS;
            
            switch (command) {
                 case DEBUG_CMD_READ_REGISTER:
                    test_result = debug_read_register_simple();
                    break;
 
                case DEBUG_CMD_WRITE_REGISTER:
                    test_result = debug_write_register_simple();
                    break;                  
 
                // case DEBUG_CMD_QSPI_FLASH_BIN_DUMP:
                //     test_result = debug_flash_bin_dump();
                //     break;    

                // case DEBUG_CMD_UART_BIN_DUMP:
                //     test_result = debug_uart_bin_dump();
                //     break;  

                case DEBUG_CMD_ITCM_FLASH_DUMP:
                    test_result = debug_itcm_flash_dump();
                    break;    

                case DEBUG_CMD_ITCM_UART_DUMP:
                    test_result = debug_itcm_uart_dump();
                    break; 

                case DEBUG_CMD_JUMP_TO_APP:
                    uart_printf(hwp_uart1, "bootloader_jump_to_application \n");	
                    bootloader_jump_to_application();
                    break; 

                case DEBUG_CMD_HELP:
                    debug_show_help();
                    break;

                case DEBUG_CMD_EXIT:
                    debug_state.debug_mode_active = 0;
                    uart_printf(hwp_uart1, "Exiting Debug Mode...\n");
                    uart_printf(hwp_uart1, "Resuming normal boot process...\n");
                    return;

                default:
                    uart_printf(hwp_uart1, "Unknown command. Type 'H' for help.\n");
                    break;
            }

            if (test_result == DTEST_FAIL) {
                debug_state.error_count++;
                uart_printf(hwp_uart1, "TEST FAILED! Error count: %d\n", debug_state.error_count);
            }
        }
    }
}
#define GPIO_REVERSE 1
int main()
{
	u16 i=0, err_cnt=0;
	u32 tmp;
	Stm32_Clock_Init(9);
    printf_test("This is a uart dummy test \n");	

//    UART_CFG1_DOWN = 0xbbbb;
//    UART_CFG2_DOWN = 0xcccc;

    uart0_init();
    printf_test("uart0 init %d\n", err_cnt);	
    uart1_init();
    printf_test("uart1 init %d\n", err_cnt);

    uart_tx_1_byte(hwp_uart1, 0x5);
    uart_tx_1_byte(hwp_uart1, 0xB);
    uart_puts(hwp_uart1, "123456789");
    printf_test("uart_puts %d\n", 0x5);

    while(1);
  if(err_cnt != 0) uvm_error_index(err_cnt);

  uvm_exit_test();
  
}
/*
int main()
{
    u16 err_cnt=0;
    u8 pa0_level = 0;
#if GPIO_REVERSE
    u8 current_pa1_level = 0;
    u8 last_pa1_level = 0;
    u32 flip_count = 0;
    u32 flip_check_time = 0;
    u32 flip_time_window = 1000;
    u32 min_flip_count = 2;
    last_pa1_level = GPIOA_READ(1);
#endif
    unsigned int xt25_id = 15;
    uint32_t* itcm_start = (uint32_t*)ITCM_DEST_ADDR;
 
    Stm32_Clock_Init(9);
    LOG_PRINTF("start rd wr = %d\n", -5);
    gpio_init();
    uart2_init();
    uart0_init();
    systick_init();
    qspi_ip6514e_init(FAST_READ);
    uart_tx_1_byte(hwp_uart1, 0x55);
    uart_printf(hwp_uart1, "\n");
    uart_tx_1_byte(hwp_uart1, 0x12);
    uart_printf(hwp_uart1, "\n");
    uart0_tx();
    uart1_tx();
  
    // enter debug mode ?
    uint32_t start_time = get_current_time_ms();
    //const uint32_t timeout_ms = 1; // 1ms
    const uint32_t timeout_ms = 5000; // 5s
    
    while((get_current_time_ms() - start_time) < timeout_ms)
    {
#if GPIO_REVERSE
        //uart2 recv 'D' ?
        if(uart_rx_ready(hwp_uart1))
        {
            char received_char = uart_rx_1_byte(hwp_uart1);
            if(received_char == 'D' || received_char == 'd')
            {
                enter_debug_mode();
            }
        }
        
        //pa1  ?
        current_pa1_level = GPIOA_READ(1);
        if(current_pa1_level != last_pa1_level)
        {
            flip_count++;
            last_pa1_level = current_pa1_level;
            
            if(flip_count == 1)
            {
                flip_check_time = get_current_time_ms();
            }
            
            if(flip_count >= min_flip_count)
            {
                if((get_current_time_ms() - flip_check_time) <= flip_time_window)
                {
                    enter_debug_mode();
                }
                else
                {
                    flip_count = 0;
                }
            }
        }
        else
        {
            if(flip_count > 0 && (get_current_time_ms() - flip_check_time) > flip_time_window)
            {
                flip_count = 0;
            }
        }
#else
        if (GPIOA_READ(1))
        {
          enter_debug_mode();
        }
#endif
    }

    pa0_level = GPIOA_READ(0);
    LOG_PRINTF("UART2: System started, GPIO PA0 = %d\n", pa0_level);

    if (!pa0_level)
    {
      LOG_PRINTF("UART2: Boot from qspi flash, loading firmware from qspi flash\n");

      xt25_read_data(0x0, (u8 *)itcm_start);
    }
    else
    {
      LOG_PRINTF("UART2: Boot from UART0, starting firmware reception via UART0\n");

      if(receive_firmware_to_itcm()) 
      {
        LOG_PRINTF("Firmware reception failed\n");
      }
    }

    LOG_PRINTF("bootloader_jump_to_application \n");	
    bootloader_jump_to_application();

  if(err_cnt != 0) uvm_error_index(err_cnt);

  uvm_exit_test();
  while(1);
}
*/
int receive_firmware_to_itcm(void)
{
    uint8_t* itcm_dest = ITCM_DEST_ADDR;
    uint32_t firmware_size = 0;
    uint32_t bytes_received = 0;
    
    for(int i = 0; i < 4; i++) {
        uint32_t head_timeout = 0;

        while(!uart_rx_ready(hwp_uart0)) {
            // head_timeout++;
            // if(head_timeout > 1000000) {
            //     LOG_PRINTF("Timeout waiting for firmware head size byte %d\n", i);
            //     return -1;
            // }
        }
        
        uint8_t byte = uart_rx_1_byte(hwp_uart0);
        *((uint8_t*)(&firmware_size) + i) = byte;
    }
    
    //LOG_PRINTF("Firmware size: %lu bytes\n", firmware_size);
    
    // if(firmware_size == 0 || firmware_size > FIRMWARE_MAX_SIZE) {
    //     LOG_PRINTF("Invalid firmware size: %lu\n", firmware_size);
    //     return -1;
    // }
    
    // LOG_PRINTF("Receiving firmware data\n");
    
    while(bytes_received < firmware_size) {
        uint32_t body_timeout = 0;

        while(!uart_rx_ready(hwp_uart0)) {
            // body_timeout++;
            // if(body_timeout > 1000000) {
            //     LOG_PRINTF("Timeout waiting for firmware body\n");
            //     return -1;
            // }
        }

        uint8_t data_byte = uart_rx_1_byte(hwp_uart0);
        
        // if(bytes_received < FIRMWARE_MAX_SIZE) {
            itcm_dest[bytes_received] = data_byte;
        // }
        
        bytes_received++;

        // if((bytes_received % 25) == 0) {
        //     LOG_PRINTF("Received: %lu/%lu bytes (%lu%%)\n", 
        //               bytes_received, firmware_size, 
        //               (bytes_received * 100) / firmware_size);
        // }
    }
    
    LOG_PRINTF("Firmware reception completed: %lu bytes\n", bytes_received);

    __DSB();
    
    return 0;
}
