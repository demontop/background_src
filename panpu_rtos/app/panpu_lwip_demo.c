#include "panpu_lwip_demo.h"

#include "../board/panpu_diag.h"
#include "../board/panpu_eth_eqos.h"
#include "../board/panpu_platform.h"
#include "../board/panpu_qspi.h"
#include "../port/lwip/eth.h"
#include "../../include/uvm_test_lib.h"

#include "FreeRTOS.h"
#include "task.h"

#include "lwip/pbuf.h"
#include "lwip/udp.h"

#include <stdbool.h>

#define PANPU_LWIP_TASK_PRIO   (tskIDLE_PRIORITY + 2U)
#define PANPU_LWIP_TASK_STACK  256U
#define PANPU_LWIP_INIT_TICKS  200U
#define PANPU_LWIP_LINK_TICKS  50U

typedef struct {
  err_t err;
  uint32_t tx_before;
  uint32_t tx_after;
  ip_addr_t dest;
} panpu_lwip_tx_context_t;

static TaskHandle_t g_panpu_lwip_task = NULL;
static StaticTask_t g_panpu_lwip_task_tcb;
static StackType_t g_panpu_lwip_task_stack[PANPU_LWIP_TASK_STACK];
static StaticTask_t g_idle_task_tcb;
static StackType_t g_idle_task_stack[configMINIMAL_STACK_SIZE];
static volatile uint32_t g_panpu_lwip_init_done = 0U;

struct netif gnetif;

static void panpu_lwip_demo_finish(int pass) {
#if (PANPU_ENABLE_LOG_PRINT != 0U)
  print_test(pass != 0 ? "DP\n" : "DF\n");
#endif
  if (pass != 0) {
    panpu_diag_mark(PANPU_DIAG_TEST_PASS);
  } else {
    panpu_diag_mark(PANPU_DIAG_TEST_FAIL);
  }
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

static void panpu_lwip_init_done(void *arg) {
  (void)arg;
  g_panpu_lwip_init_done = 1U;
}

static int panpu_lwip_wait_for_init(void) {
  TickType_t deadline = xTaskGetTickCount() + PANPU_LWIP_INIT_TICKS;

  while (g_panpu_lwip_init_done == 0U) {
    if (xTaskGetTickCount() >= deadline) {
      return -1;
    }
    vTaskDelay(1U);
  }

  return 0;
}

static int panpu_lwip_network_init(void) {
  ip4_addr_t ipaddr;
  ip4_addr_t netmask;
  ip4_addr_t gw;
  TickType_t deadline;

  panpu_diag_putc('L');
#if (PANPU_ENABLE_LOG_PRINT != 0U)
  print_test("L\n");
#endif
  g_panpu_lwip_init_done = 0U;
  tcpip_init(panpu_lwip_init_done, NULL);
  if (panpu_lwip_wait_for_init() != 0) {
    return -1;
  }

  panpu_diag_putc('I');
#if (PANPU_ENABLE_LOG_PRINT != 0U)
  print_test("I\n");
#endif
  IP4_ADDR(&ipaddr, IP_ADDR0, IP_ADDR1, IP_ADDR2, IP_ADDR3);
  IP4_ADDR(&netmask, NETMASK_ADDR0, NETMASK_ADDR1, NETMASK_ADDR2,
           NETMASK_ADDR3);
  IP4_ADDR(&gw, GW_ADDR0, GW_ADDR1, GW_ADDR2, GW_ADDR3);

  if (netif_add(&gnetif, &ipaddr, &netmask, &gw, NULL, ethernetif_init,
                tcpip_input) == NULL) {
    return -2;
  }

  netif_set_default(&gnetif);
  ethernet_link_check_state(&gnetif);

  deadline = xTaskGetTickCount() + PANPU_LWIP_LINK_TICKS;
  while (!netif_is_link_up(&gnetif) || !netif_is_up(&gnetif)) {
    if (xTaskGetTickCount() >= deadline) {
      break;
    }
    ethernet_link_check_state(&gnetif);
    vTaskDelay(1U);
  }

  if (!netif_is_link_up(&gnetif) || !netif_is_up(&gnetif)) {
    return -3;
  }

  panpu_diag_putc('N');
#if (PANPU_ENABLE_LOG_PRINT != 0U)
  print_test("N\n");
#endif
  return 0;
}

static void panpu_lwip_tx_callback(void *arg) {
  panpu_lwip_tx_context_t *ctx = (panpu_lwip_tx_context_t *)arg;
  struct udp_pcb *pcb = NULL;
  struct pbuf *p = NULL;
  const panpu_eth_eqos_diag_t *diag;
  static const char payload[] = "panpu_lwip";

  ctx->err = ERR_VAL;
  diag = panpu_eth_eqos_diag_get();
  ctx->tx_before = diag->tx_submit_count;

  etharp_gratuitous(&gnetif);

  pcb = udp_new_ip_type(IPADDR_TYPE_V4);
  if (pcb == NULL) {
    ctx->err = ERR_MEM;
    goto done;
  }

  ctx->err = udp_bind(pcb, IP4_ADDR_ANY, LOCAL_PORT);
  if (ctx->err != ERR_OK) {
    goto done;
  }

  p = pbuf_alloc(PBUF_TRANSPORT, (u16_t)(sizeof(payload) - 1U), PBUF_RAM);
  if (p == NULL) {
    ctx->err = ERR_MEM;
    goto done;
  }

  if (pbuf_take(p, payload, sizeof(payload) - 1U) != ERR_OK) {
    ctx->err = ERR_MEM;
    goto done;
  }

  ctx->err = udp_sendto(pcb, p, &ctx->dest, DEST_PORT);

done:
  diag = panpu_eth_eqos_diag_get();
  ctx->tx_after = diag->tx_submit_count;
  if (p != NULL) {
    pbuf_free(p);
  }
  if (pcb != NULL) {
    udp_remove(pcb);
  }
}

static int panpu_lwip_emit_probe(void) {
  panpu_lwip_tx_context_t ctx;
  err_t callback_rc;

  IP_ADDR4(&ctx.dest, DEST_IP_ADDR0, DEST_IP_ADDR1, DEST_IP_ADDR2,
           DEST_IP_ADDR3);
  ctx.err = ERR_VAL;
  ctx.tx_before = 0U;
  ctx.tx_after = 0U;

  panpu_diag_putc('A');
#if (PANPU_ENABLE_LOG_PRINT != 0U)
  print_test("A\n");
#endif
  callback_rc =
      tcpip_callback_with_block(panpu_lwip_tx_callback, &ctx, 1U);
  if ((callback_rc != ERR_OK) || (ctx.err != ERR_OK && ctx.err != ERR_RTE)) {
    return -1;
  }

  if (ctx.tx_after <= ctx.tx_before) {
    return -2;
  }

  panpu_diag_putc('U');
#if (PANPU_ENABLE_LOG_PRINT != 0U)
  print_test("U\n");
#endif
  return 0;
}

static void panpu_lwip_demo_task(void *arg) {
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
    panpu_lwip_demo_finish(0);
  }

  rc = panpu_lwip_network_init();
  if (rc != 0) {
    panpu_diag_putc('X');
    panpu_diag_putc('N');
#if (PANPU_ENABLE_LOG_PRINT != 0U)
    print_test("XN\n");
#endif
    panpu_lwip_demo_finish(0);
  }

  rc = panpu_lwip_emit_probe();
  if (rc != 0) {
    panpu_diag_putc('X');
    panpu_diag_putc('U');
#if (PANPU_ENABLE_LOG_PRINT != 0U)
    print_test("XU\n");
#endif
    panpu_lwip_demo_finish(0);
  }

  panpu_diag_putc('D');
#if (PANPU_ENABLE_LOG_PRINT != 0U)
  print_test("D\n");
#endif
  panpu_lwip_demo_finish(1);
}

void panpu_lwip_demo_start(void) {
  if (g_panpu_lwip_task != NULL) {
    return;
  }

  g_panpu_lwip_task = xTaskCreateStatic(
      panpu_lwip_demo_task, "lwip", PANPU_LWIP_TASK_STACK, NULL,
      PANPU_LWIP_TASK_PRIO, g_panpu_lwip_task_stack, &g_panpu_lwip_task_tcb);
  if (g_panpu_lwip_task == NULL) {
    panpu_diag_putc('X');
    panpu_diag_putc('C');
#if (PANPU_ENABLE_LOG_PRINT != 0U)
    print_test("XC\n");
#endif
    panpu_diag_mark(PANPU_DIAG_TEST_FAIL);
    panpu_diag_mark(PANPU_DIAG_TEST_FINISH);
    panpu_diag_mark(PANPU_DIAG_TEST_QUIT);
    return;
  }

  panpu_diag_putc('C');
#if (PANPU_ENABLE_LOG_PRINT != 0U)
  print_test("C\n");
#endif
}
