/*
 * ltrun entry for the PaNPU RTOS + LwIP flash bring-up flow.
 * main() lives in panpu_rtos/app/main_lwip.c.
 */

#ifdef VECT_TAB_FLASH
#define PANPU_ENABLE_ITM_TRACE 1U
#else
#define PANPU_ENABLE_ITM_TRACE 0U
#endif

#define PANPU_ENABLE_ICACHE 0U
#define PANPU_ENABLE_DCACHE 0U
#define PANPU_ENABLE_DWT_TIMER 0U
#define PANPU_ENABLE_LOG_PRINT 1U
#define PANPU_DIAG_ENABLE_STAGE_CODES 1U
#define PANPU_DIAG_ENABLE_AXI_MIRROR 0U
#define PANPU_DIAG_AXI_MIRROR_BASE 0x40160000U

#define PANPU_ENABLE_LWIP_STACK 1U
#define PANPU_ENABLE_NETWORK_DEMO 1U
#define PANPU_ENABLE_BRINGUP_DEMO 0U
#define PANPU_ETH_EXTERNAL_BOARD_IMPL 1U

#define PANPU_QSPI_SIM_CONTROLLER_BASE 0x400c0000UL
#define PANPU_QSPI_CONTROLLER_BASE PANPU_QSPI_SIM_CONTROLLER_BASE
#define PANPU_QSPI_ENABLE_CLOCK_INIT 0U
#define PANPU_QSPI_CAPTURE_MODULE_ID 0U

#ifdef VECT_TAB_FLASH
#define PANPU_QSPI_SKIP_BOARD_INIT 1U
#define PANPU_QSPI_FLASH_BOOT_VALIDATE_ONLY 1U
#else
#define PANPU_QSPI_SKIP_BOARD_INIT 0U
#define PANPU_QSPI_FLASH_BOOT_VALIDATE_ONLY 0U
#endif

#define configUSE_MUTEXES 1
#define configUSE_COUNTING_SEMAPHORES 1
#define configSUPPORT_DYNAMIC_ALLOCATION 1
#define configTOTAL_HEAP_SIZE ((size_t)(32U * 1024U))

#define PANPU_LWIP_USE_STATIC_SYS_ARCH 1
#define PANPU_LWIP_EQOS_USE_SMOKE_INIT 1
#define PANPU_LWIP_EQOS_CLOCK_INIT 1
#define PANPU_ETH_EQOS_ENABLE_EXTENDED_DEBUG 0
#define PANPU_LWIP_VERBOSE_STAGE_CODES 1

#define LWIP_TCP 0
#define LWIP_UDP 1
#define LWIP_RAW 0
#define LWIP_ICMP 0
#define LWIP_IGMP 0
#define LWIP_DNS 0
#define LWIP_DHCP 0
#define LWIP_NETCONN 0
#define LWIP_SOCKET 0
#define LWIP_STATS 0
#define LWIP_DEBUG 0
#define MEM_SIZE (2 * 1024)
#define MEMP_NUM_PBUF 4
#define MEMP_NUM_UDP_PCB 2
#define MEMP_NUM_SYS_TIMEOUT 6
#define PBUF_POOL_SIZE 4
#define PBUF_POOL_BUFSIZE 256
#define DEFAULT_UDP_RECVMBOX_SIZE 4
#define DEFAULT_THREAD_STACKSIZE 384
#define TCPIP_THREAD_STACKSIZE 256
#define TCPIP_MBOX_SIZE 4

#ifndef PANPU_ETH_EQOS_BASE
#define PANPU_ETH_EQOS_BASE 0x40050000UL
#endif

#ifndef PANPU_ETH_DESC_LOW_BASE
#define PANPU_ETH_DESC_LOW_BASE 0x80000000UL
#endif

#ifndef PANPU_ETH_DESC_DMA_HIGH
#define PANPU_ETH_DESC_DMA_HIGH 0x00000001UL
#endif

#include "../../panpu_rtos/third_party/FreeRTOS/list.c"
#include "../../panpu_rtos/third_party/FreeRTOS/tasks.c"
#include "../../panpu_rtos/third_party/FreeRTOS/queue.c"
#include "../../panpu_rtos/third_party/FreeRTOS/portable/GCC/ARM_CM7/r0p1/port.c"
#include "../../panpu_rtos/third_party/FreeRTOS/portable/MemMang/heap_4.c"

#include "../../panpu_rtos/board/panpu_platform.c"
#include "../../include/cdns_qspi.c"
#include "../../panpu_rtos/board/panpu_qspi.c"
#include "../../panpu_rtos/board/panpu_eth_driver.c"
#include "../../panpu_rtos/board/panpu_eth_eqos.c"
#include "../../panpu_rtos/board/panpu_interrupts.c"

#include "../../panpu_rtos/port/lwip/sys_arch.c"
#include "../../panpu_rtos/port/lwip/ethernetif.c"

#include "../../panpu_rtos/third_party/LwIP/api/tcpip.c"
#include "../../panpu_rtos/third_party/LwIP/core/def.c"
#include "../../panpu_rtos/third_party/LwIP/core/inet_chksum.c"
#include "../../panpu_rtos/third_party/LwIP/core/init.c"
#include "../../panpu_rtos/third_party/LwIP/core/ip.c"
#include "../../panpu_rtos/third_party/LwIP/core/mem.c"
#include "../../panpu_rtos/third_party/LwIP/core/memp.c"
#include "../../panpu_rtos/third_party/LwIP/core/netif.c"
#include "../../panpu_rtos/third_party/LwIP/core/pbuf.c"
#include "../../panpu_rtos/third_party/LwIP/core/stats.c"
#include "../../panpu_rtos/third_party/LwIP/core/sys.c"
#include "../../panpu_rtos/third_party/LwIP/core/timeouts.c"
#include "../../panpu_rtos/third_party/LwIP/core/udp.c"
#include "../../panpu_rtos/third_party/LwIP/core/ipv4/etharp.c"
#include "../../panpu_rtos/third_party/LwIP/core/ipv4/ip4.c"
#include "../../panpu_rtos/third_party/LwIP/core/ipv4/ip4_addr.c"
#include "../../panpu_rtos/third_party/LwIP/core/ipv4/ip4_frag.c"
#include "../../panpu_rtos/third_party/LwIP/netif/ethernet.c"

#include "../../panpu_rtos/app/main_lwip.c"
#include "../../panpu_rtos/app/panpu_lwip_demo.c"
