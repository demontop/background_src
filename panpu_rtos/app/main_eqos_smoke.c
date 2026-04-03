#include "../board/panpu_diag.h"
#include "../board/panpu_eth_driver.h"
#include "../board/panpu_eth_eqos.h"
#include "../../include/uvm_test_lib.h"

#include <string.h>

#ifndef PANPU_ETH_DESC_LOW_BASE
#define PANPU_ETH_DESC_LOW_BASE 0x80000000UL
#endif

#ifndef PANPU_ETH_DESC_DMA_HIGH
#define PANPU_ETH_DESC_DMA_HIGH 0x00000001UL
#endif

#ifndef PANPU_ETH_DESC_RING_SIZE
#define PANPU_ETH_DESC_RING_SIZE 4U
#endif

#ifndef PANPU_ETH_BUFFER_STRIDE
#define PANPU_ETH_BUFFER_STRIDE 2048U
#endif

#ifndef PANPU_ETH_MIN_FRAME_SIZE
#define PANPU_ETH_MIN_FRAME_SIZE 60U
#endif

#define PANPU_EQOS_DESC_BYTES      16U
#define PANPU_EQOS_TX_DESC_OWN     0x80000000U
#define PANPU_EQOS_TX_DESC_FD      0x20000000U
#define PANPU_EQOS_TX_DESC_LD      0x10000000U
#define PANPU_EQOS_RX_DESC_OWN     0x80000000U
#define PANPU_EQOS_RX_DESC_BUF1V   0x01000000U
#define PANPU_EQOS_SMOKE_FRAME_LEN 60U

static void panpu_eqos_smoke_log(const char *tag) {
  panpu_diag_putc(tag[0]);
  if (tag[1] != '\0') {
    panpu_diag_putc(tag[1]);
  }
#if (PANPU_ENABLE_LOG_PRINT != 0U)
  printf_test("%s\n", tag);
#endif
}

static void panpu_eqos_smoke_finish(int pass) {
#if (PANPU_ENABLE_LOG_PRINT != 0U)
  print_test(pass != 0 ? "EQOS_PASS\n" : "EQOS_FAIL\n");
#endif
  panpu_diag_mark(pass != 0 ? PANPU_DIAG_TEST_PASS : PANPU_DIAG_TEST_FAIL);
  panpu_diag_mark(PANPU_DIAG_TEST_FINISH);
  panpu_diag_mark(PANPU_DIAG_TEST_QUIT);
  uvm_exit_test();

  for (;;) {
  }
}

static int panpu_eqos_smoke_fail(const char *reason) {
  const panpu_eth_eqos_diag_t *diag = panpu_eth_eqos_diag_get();

  panpu_diag_putc('X');
#if (PANPU_ENABLE_LOG_PRINT != 0U)
  printf_test("EQOS smoke failure: %s stage=0x%x err=%d tx=%u start=%u\n",
              reason, diag->last_stage, diag->last_error, diag->tx_submit_count,
              diag->start_count);
#endif
  return -1;
}

static void panpu_eqos_smoke_build_frame(uint8_t *frame, const uint8_t *mac) {
  size_t i;

  frame[0] = 0x00U;
  frame[1] = 0x00U;
  frame[2] = 0x00U;
  frame[3] = 0x00U;
  frame[4] = 0x44U;
  frame[5] = 0x55U;

  frame[6] = mac[5];
  frame[7] = mac[4];
  frame[8] = mac[3];
  frame[9] = mac[2];
  frame[10] = mac[1];
  frame[11] = mac[0];

  frame[12] = 0x08U;
  frame[13] = 0x00U;

  for (i = 14U; i < PANPU_EQOS_SMOKE_FRAME_LEN; i++) {
    frame[i] = (uint8_t)i;
  }
}

static int panpu_eqos_smoke_expect(int condition, const char *reason) {
  if (condition != 0) {
    return 0;
  }

  return panpu_eqos_smoke_fail(reason);
}

int main(void) {
  panpu_eth_driver_t driver;
  panpu_eth_init_t init_cfg;
  panpu_eth_eqos_debug_snapshot_t snapshot;
  const panpu_eth_eqos_diag_t *diag;
  uint8_t frame[PANPU_EQOS_SMOKE_FRAME_LEN];
  uintptr_t expected_tx_desc_addr;
  uintptr_t expected_rx_desc_addr;
  uintptr_t expected_tx_buffer_addr;
  int rc;

  memset(&driver, 0, sizeof(driver));
  memset(&init_cfg, 0, sizeof(init_cfg));
  memset(frame, 0, sizeof(frame));

  init_cfg.mac[0] = 0x66U;
  init_cfg.mac[1] = 0x55U;
  init_cfg.mac[2] = 0x44U;
  init_cfg.mac[3] = 0x33U;
  init_cfg.mac[4] = 0x22U;
  init_cfg.mac[5] = 0x12U;
  init_cfg.rx_buffer_size = PANPU_ETH_BUFFER_STRIDE;

  expected_tx_desc_addr = (uintptr_t)PANPU_ETH_DESC_LOW_BASE;
  expected_rx_desc_addr =
      (uintptr_t)PANPU_ETH_DESC_LOW_BASE +
      (uintptr_t)(PANPU_ETH_DESC_RING_SIZE * PANPU_EQOS_DESC_BYTES);
  expected_tx_buffer_addr =
      (uintptr_t)PANPU_ETH_DESC_LOW_BASE +
      (uintptr_t)(PANPU_ETH_DESC_RING_SIZE * 2U * PANPU_EQOS_DESC_BYTES);

  Stm32_Clock_Init(9);
  panpu_diag_mark(PANPU_DIAG_TEST_START);
  panpu_eqos_smoke_log("E0");

  rc = panpu_eth_driver_init(&driver, &init_cfg);
  if (rc != 0) {
    panpu_eqos_smoke_fail("driver_init");
    panpu_eqos_smoke_finish(0);
  }

  diag = panpu_eth_eqos_diag_get();
  if (panpu_eqos_smoke_expect(panpu_eth_driver_hw_ready(&driver),
                              "driver_hw_ready") != 0 ||
      panpu_eqos_smoke_expect(diag->init_count == 1U, "init_count") != 0 ||
      panpu_eqos_smoke_expect(diag->last_error == 0, "init_last_error") != 0 ||
      panpu_eqos_smoke_expect(panpu_eth_eqos_debug_snapshot(&snapshot) == 0,
                              "snapshot_after_init") != 0 ||
      panpu_eqos_smoke_expect(snapshot.initialized == 1U, "snapshot_initialized") != 0 ||
      panpu_eqos_smoke_expect(snapshot.started == 0U, "snapshot_not_started") != 0 ||
      panpu_eqos_smoke_expect(snapshot.tx_list_ha == PANPU_ETH_DESC_DMA_HIGH,
                              "tx_list_ha") != 0 ||
      panpu_eqos_smoke_expect(snapshot.rx_list_ha == PANPU_ETH_DESC_DMA_HIGH,
                              "rx_list_ha") != 0 ||
      panpu_eqos_smoke_expect(snapshot.tx_list_la == (uint32_t)expected_tx_desc_addr,
                              "tx_list_la") != 0 ||
      panpu_eqos_smoke_expect(snapshot.rx_list_la == (uint32_t)expected_rx_desc_addr,
                              "rx_list_la") != 0 ||
      panpu_eqos_smoke_expect((snapshot.tx_ringlen & 0x3FFU) ==
                                  (PANPU_ETH_DESC_RING_SIZE - 1U),
                              "tx_ringlen") != 0 ||
      panpu_eqos_smoke_expect((snapshot.rx_ringlen & 0x3FFU) ==
                                  (PANPU_ETH_DESC_RING_SIZE - 1U),
                              "rx_ringlen") != 0 ||
      panpu_eqos_smoke_expect(snapshot.tx_desc_addr == expected_tx_desc_addr,
                              "tx_desc_addr") != 0 ||
      panpu_eqos_smoke_expect(snapshot.tx_buffer_addr == expected_tx_buffer_addr,
                              "tx_buffer_addr") != 0 ||
      panpu_eqos_smoke_expect(snapshot.tx_desc[0] ==
                                  (uint32_t)expected_tx_buffer_addr,
                              "tx_desc_buf_ptr") != 0 ||
      panpu_eqos_smoke_expect(snapshot.tx_desc[1] == PANPU_ETH_DESC_DMA_HIGH,
                              "tx_desc_dma_hi") != 0 ||
      panpu_eqos_smoke_expect(snapshot.tx_desc[2] == 0U, "tx_desc2_init") != 0 ||
      panpu_eqos_smoke_expect(snapshot.tx_desc[3] == 0U, "tx_desc3_init") != 0 ||
      panpu_eqos_smoke_expect((snapshot.rx_desc[3] &
                               (PANPU_EQOS_RX_DESC_OWN | PANPU_EQOS_RX_DESC_BUF1V)) ==
                                  (PANPU_EQOS_RX_DESC_OWN | PANPU_EQOS_RX_DESC_BUF1V),
                              "rx_desc_ready") != 0) {
    panpu_eqos_smoke_finish(0);
  }

  panpu_eqos_smoke_log("E1");

  rc = panpu_eth_driver_start(&driver);
  if (rc != 0) {
    panpu_eqos_smoke_fail("driver_start");
    panpu_eqos_smoke_finish(0);
  }

  if (panpu_eqos_smoke_expect(panpu_eth_driver_get_link(&driver) ==
                                  PANPU_ETH_LINK_1G_FULL,
                              "link_state") != 0 ||
      panpu_eqos_smoke_expect(panpu_eth_eqos_debug_snapshot(&snapshot) == 0,
                              "snapshot_after_start") != 0 ||
      panpu_eqos_smoke_expect(snapshot.started == 1U, "snapshot_started") != 0 ||
      panpu_eqos_smoke_expect((snapshot.tx_ctrl & 0x1U) != 0U, "tx_dma_started") != 0 ||
      panpu_eqos_smoke_expect((snapshot.rx_ctrl & 0x1U) != 0U, "rx_dma_started") != 0) {
    panpu_eqos_smoke_finish(0);
  }

  panpu_eqos_smoke_log("E2");

  panpu_eqos_smoke_build_frame(frame, init_cfg.mac);
  rc = panpu_eth_driver_output(&driver, frame, sizeof(frame));
  if (rc != 0) {
    panpu_eqos_smoke_fail("driver_output");
    panpu_eqos_smoke_finish(0);
  }

  diag = panpu_eth_eqos_diag_get();
  if (panpu_eqos_smoke_expect(diag->tx_submit_count == 1U, "tx_submit_count") != 0 ||
      panpu_eqos_smoke_expect(diag->last_tx_desc_index == 0U, "last_tx_desc_index") != 0 ||
      panpu_eqos_smoke_expect(diag->last_tx_length == PANPU_ETH_MIN_FRAME_SIZE,
                              "last_tx_length") != 0 ||
      panpu_eqos_smoke_expect(panpu_eth_eqos_debug_snapshot(&snapshot) == 0,
                              "snapshot_after_tx") != 0 ||
      panpu_eqos_smoke_expect(snapshot.tx_index == 1U, "tx_index_advance") != 0 ||
      panpu_eqos_smoke_expect(snapshot.tx_tail == (uint32_t)expected_tx_desc_addr,
                              "tx_tail") != 0 ||
      panpu_eqos_smoke_expect(snapshot.tx_desc[2] == PANPU_EQOS_SMOKE_FRAME_LEN,
                              "tx_desc_length") != 0 ||
      panpu_eqos_smoke_expect((snapshot.tx_desc[3] &
                               (PANPU_EQOS_TX_DESC_OWN | PANPU_EQOS_TX_DESC_FD |
                                PANPU_EQOS_TX_DESC_LD)) ==
                                  (PANPU_EQOS_TX_DESC_OWN | PANPU_EQOS_TX_DESC_FD |
                                   PANPU_EQOS_TX_DESC_LD),
                              "tx_desc_own_fd_ld") != 0 ||
      panpu_eqos_smoke_expect(memcmp(snapshot.tx_buffer, frame, sizeof(frame)) == 0,
                              "tx_buffer_match") != 0) {
    panpu_eqos_smoke_finish(0);
  }

  panpu_eqos_smoke_log("E3");
  panpu_eth_driver_stop(&driver);
  panpu_eth_driver_deinit(&driver);
  panpu_eqos_smoke_finish(1);
}
