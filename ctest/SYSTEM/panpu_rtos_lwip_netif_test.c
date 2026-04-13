/*
 * Isolated PaNPU RTOS + LwIP post-I bring-up test.
 *
 * This CTEST still starts tcpip_thread so the system reaches the same state as
 * the original lwIP demo at the "I" marker, then it only exercises the path
 * after I: netif_add -> ethernetif_init -> ETH driver init/start -> link up.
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
#define PANPU_ENABLE_NETWORK_DEMO 0U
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

#include "../../include/sys.h"
#include "../../include/uvm_test_lib.h"
#include "../../panpu_rtos/board/panpu_diag.h"
#include "../../panpu_rtos/board/panpu_qspi.h"
#include "../../panpu_rtos/config/eth_param.h"

#include "FreeRTOS.h"
#include "task.h"
#include "lwip/netif.h"
#include "lwip/tcpip.h"

#define PANPU_LWIP_NETIF_TASK_PRIO  (tskIDLE_PRIORITY + 2U)
#define PANPU_LWIP_NETIF_TASK_STACK 256U
#define PANPU_LWIP_NETIF_INIT_TICKS 200U
#define PANPU_LWIP_NETIF_LINK_TICKS 50U

static TaskHandle_t g_panpu_lwip_netif_task = NULL;
static StaticTask_t g_panpu_lwip_netif_task_tcb;
static StackType_t g_panpu_lwip_netif_task_stack[PANPU_LWIP_NETIF_TASK_STACK];
static StaticTask_t g_idle_task_tcb;
static StackType_t g_idle_task_stack[configMINIMAL_STACK_SIZE];
static volatile uint32_t g_panpu_lwip_netif_init_done = 0U;

struct netif gnetif;

static void panpu_lwip_netif_finish(int pass) {
#if (PANPU_ENABLE_LOG_PRINT != 0U)
  print_test(pass != 0 ? "NI_PASS\n" : "NI_FAIL\n");
#endif
  panpu_diag_mark(pass != 0 ? PANPU_DIAG_TEST_PASS : PANPU_DIAG_TEST_FAIL);
  panpu_diag_mark(PANPU_DIAG_TEST_FINISH);
  panpu_diag_mark(PANPU_DIAG_TEST_QUIT);
  uvm_exit_test();

  for (;;) {
  }
}

void vApplicationGetIdleTaskMemory(StaticTask_t **ppxIdleTaskTCBBuffer,
                                   StackType_t **ppxIdleTaskStackBuffer,
                                   uint32_t *pulIdleTaskStackSize) {
  *ppxIdleTaskTCBBuffer = &g_idle_task_tcb;
  *ppxIdleTaskStackBuffer = g_idle_task_stack;
  *pulIdleTaskStackSize = (uint32_t)configMINIMAL_STACK_SIZE;
}

static void panpu_lwip_netif_init_done(void *arg) {
  (void)arg;
  g_panpu_lwip_netif_init_done = 1U;
}

static int panpu_lwip_netif_wait_for_tcpip(void) {
  TickType_t deadline = xTaskGetTickCount() + PANPU_LWIP_NETIF_INIT_TICKS;

  while (g_panpu_lwip_netif_init_done == 0U) {
    if (xTaskGetTickCount() >= deadline) {
      return -1;
    }
    vTaskDelay(1U);
  }

  return 0;
}

static int panpu_lwip_netif_reach_i(void) {
  g_panpu_lwip_netif_init_done = 0U;
  tcpip_init(panpu_lwip_netif_init_done, NULL);
  if (panpu_lwip_netif_wait_for_tcpip() != 0) {
    return -1;
  }

  panpu_diag_putc('I');
#if (PANPU_ENABLE_LOG_PRINT != 0U)
  print_test("I\n");
#endif
  return 0;
}

static int panpu_lwip_netif_test_after_i(void) {
  ip4_addr_t ipaddr;
  ip4_addr_t netmask;
  ip4_addr_t gw;
  TickType_t deadline;

  IP4_ADDR(&ipaddr, IP_ADDR0, IP_ADDR1, IP_ADDR2, IP_ADDR3);
  IP4_ADDR(&netmask, NETMASK_ADDR0, NETMASK_ADDR1, NETMASK_ADDR2,
           NETMASK_ADDR3);
  IP4_ADDR(&gw, GW_ADDR0, GW_ADDR1, GW_ADDR2, GW_ADDR3);

  panpu_diag_putc('F');
#if (PANPU_ENABLE_LOG_PRINT != 0U)
  print_test("F\n");
#endif
  if (netif_add(&gnetif, &ipaddr, &netmask, &gw, NULL, ethernetif_init,
                tcpip_input) == NULL) {
    return -2;
  }

  panpu_diag_putc('H');
#if (PANPU_ENABLE_LOG_PRINT != 0U)
  print_test("H\n");
#endif
  netif_set_default(&gnetif);
  ethernet_link_check_state(&gnetif);

  deadline = xTaskGetTickCount() + PANPU_LWIP_NETIF_LINK_TICKS;
  while (!netif_is_link_up(&gnetif) || !netif_is_up(&gnetif)) {
    if (xTaskGetTickCount() >= deadline) {
      return -3;
    }
    ethernet_link_check_state(&gnetif);
    vTaskDelay(1U);
  }

  panpu_diag_putc('N');
#if (PANPU_ENABLE_LOG_PRINT != 0U)
  print_test("N\n");
#endif
  return 0;
}

static void panpu_lwip_netif_task(void *arg) {
  int rc;

  (void)arg;
  panpu_diag_putc('T');
#if (PANPU_ENABLE_LOG_PRINT != 0U)
  print_test("T\n");
#endif

  panpu_diag_putc('Q');
#if (PANPU_ENABLE_LOG_PRINT != 0U)
  print_test("Q\n");
#endif
  rc = panpu_qspi_flash_boot_validate();
  if (rc != PANPU_QSPI_OK) {
    panpu_diag_putc('X');
    panpu_diag_putc('Q');
#if (PANPU_ENABLE_LOG_PRINT != 0U)
    print_test("XQ\n");
#endif
    panpu_lwip_netif_finish(0);
  }

  rc = panpu_lwip_netif_reach_i();
  if (rc != 0) {
    panpu_diag_putc('X');
    panpu_diag_putc('I');
#if (PANPU_ENABLE_LOG_PRINT != 0U)
    print_test("XI\n");
#endif
    panpu_lwip_netif_finish(0);
  }

  rc = panpu_lwip_netif_test_after_i();
  if (rc != 0) {
    panpu_diag_putc('X');
    panpu_diag_putc(rc == -2 ? 'F' : 'N');
#if (PANPU_ENABLE_LOG_PRINT != 0U)
    print_test(rc == -2 ? "XF\n" : "XN\n");
#endif
    panpu_lwip_netif_finish(0);
  }

  panpu_lwip_netif_finish(1);
}

int main(void) {
  panpu_diag_mark(PANPU_DIAG_TEST_START);
  panpu_diag_putc('M');
#if (PANPU_ENABLE_LOG_PRINT != 0U)
  print_test("M\n");
#endif

#if defined(PANPU_LWIP_EQOS_CLOCK_INIT) && (PANPU_LWIP_EQOS_CLOCK_INIT != 0U)
  Stm32_Clock_Init(9);
#endif
  panpu_platform_init();
  panpu_diag_putc('P');
#if (PANPU_ENABLE_LOG_PRINT != 0U)
  print_test("P\n");
#endif

  g_panpu_lwip_netif_task = xTaskCreateStatic(
      panpu_lwip_netif_task, "netif", PANPU_LWIP_NETIF_TASK_STACK, NULL,
      PANPU_LWIP_NETIF_TASK_PRIO, g_panpu_lwip_netif_task_stack,
      &g_panpu_lwip_netif_task_tcb);
  if (g_panpu_lwip_netif_task == NULL) {
    panpu_diag_putc('X');
    panpu_diag_putc('C');
#if (PANPU_ENABLE_LOG_PRINT != 0U)
    print_test("XC\n");
#endif
    panpu_lwip_netif_finish(0);
  }

  panpu_diag_putc('S');
#if (PANPU_ENABLE_LOG_PRINT != 0U)
  print_test("S\n");
#endif
  vTaskStartScheduler();

  panpu_diag_putc('E');
#if (PANPU_ENABLE_LOG_PRINT != 0U)
  print_test("E\n");
#endif
  panpu_lwip_netif_finish(0);
}
