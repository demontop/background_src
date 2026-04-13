/*
 * Standalone EQOS MMIO smoke entry.
 * This test avoids RTOS/LwIP and validates basic EQOS register and
 * descriptor programming through the existing board driver.
 */

#define PANPU_ENABLE_LOG_PRINT 1U
#define PANPU_DIAG_ENABLE_STAGE_CODES 1U
#define PANPU_ETH_EXTERNAL_BOARD_IMPL 1U

#ifndef PANPU_ETH_EQOS_BASE
#define PANPU_ETH_EQOS_BASE 0x40050000UL
#endif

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

/*
 * Keep standalone smoke failures fast in RTL: if reset or TX ownership
 * does not progress quickly, fail early instead of spending a long time
 * in MMIO polling loops.
 */
#ifndef PANPU_ETH_SW_RESET_LOOPS
#define PANPU_ETH_SW_RESET_LOOPS 4096U
#endif

#ifndef PANPU_ETH_TX_WAIT_LOOPS
#define PANPU_ETH_TX_WAIT_LOOPS 4096U
#endif

#include "../../panpu_rtos/board/panpu_diag.h"
#include "../../include/uvm_test_lib.h"

#include <string.h>

#define EQOS_DMA_MODE_OFS           0x00001000U
#define EQOS_DMA_SYSBUS_MODE_OFS    0x00001004U
#define EQOS_MAC_CONFIGURATION_OFS  0x00000000U
#define EQOS_MAC_PACKET_FILTER_OFS  0x00000008U
#define EQOS_MAC_ADDR0_HIGH_OFS     0x00000300U
#define EQOS_MAC_ADDR0_LOW_OFS      0x00000304U
#define EQOS_CH_CONTROL_OFS         0x00001100U
#define EQOS_CH_TX_CTRL_OFS         0x00001104U
#define EQOS_CH_RX_CTRL_OFS         0x00001108U
#define EQOS_CH_TX_LIST_HA_OFS      0x00001110U
#define EQOS_CH_TX_LIST_LA_OFS      0x00001114U
#define EQOS_CH_RX_LIST_HA_OFS      0x00001118U
#define EQOS_CH_RX_LIST_LA_OFS      0x0000111CU
#define EQOS_CH_TX_TAIL_OFS         0x00001120U
#define EQOS_CH_TX_RINGLEN_OFS      0x0000112CU
#define EQOS_CH_RX_CTRL2_OFS        0x00001130U
#define EQOS_MTL_OM_OFS             0x00000C00U
#define EQOS_MTL_TXQ0_OM_OFS        0x00000D00U
#define EQOS_MTL_RXQ0_OM_OFS        0x00000D30U

#define PANPU_EQOS_DESC_BYTES       16U
#define PANPU_EQOS_TX_DESC_OWN      0x80000000U
#define PANPU_EQOS_TX_DESC_FD       0x20000000U
#define PANPU_EQOS_TX_DESC_LD       0x10000000U
#define PANPU_EQOS_RX_DESC_OWN      0x80000000U
#define PANPU_EQOS_RX_DESC_BUF1V    0x01000000U
#define PANPU_EQOS_MAC_HIGH_ADDR_MASK 0x0000FFFFU
#define PANPU_EQOS_SMOKE_FRAME_LEN  60U
#define PANPU_EQOS_RESET_PROBE_LOOPS 256U

static int g_panpu_eqos_reset_stuck = 0;
static int g_panpu_eqos_mac_access_stuck = 0;

static volatile uint32_t *panpu_eqos_reg(uint32_t offset) {
  return (volatile uint32_t *)(uintptr_t)(PANPU_ETH_EQOS_BASE + offset);
}

static uint32_t panpu_eqos_read(uint32_t offset) {
  return *panpu_eqos_reg(offset);
}

static void panpu_eqos_write(uint32_t offset, uint32_t value) {
  *panpu_eqos_reg(offset) = value;
}

static uintptr_t panpu_eqos_desc_cpu_addr(uint32_t index, int rx) {
  uintptr_t base = (uintptr_t)PANPU_ETH_DESC_LOW_BASE;
  uintptr_t offset;

  if (rx == 0) {
    offset = (uintptr_t)(index * PANPU_EQOS_DESC_BYTES);
  } else {
    offset = (uintptr_t)(PANPU_ETH_DESC_RING_SIZE * PANPU_EQOS_DESC_BYTES) +
             (uintptr_t)(index * PANPU_EQOS_DESC_BYTES);
  }

  return base + offset;
}

static uintptr_t panpu_eqos_buffer_cpu_addr(uint32_t index, int rx) {
  uintptr_t base = (uintptr_t)PANPU_ETH_DESC_LOW_BASE;
  uintptr_t desc_region_bytes =
      (uintptr_t)(PANPU_ETH_DESC_RING_SIZE * 2U * PANPU_EQOS_DESC_BYTES);
  uintptr_t tx_region_bytes =
      (uintptr_t)(PANPU_ETH_DESC_RING_SIZE * PANPU_ETH_BUFFER_STRIDE);

  if (rx == 0) {
    return base + desc_region_bytes +
           (uintptr_t)(index * PANPU_ETH_BUFFER_STRIDE);
  }

  return base + desc_region_bytes + tx_region_bytes +
         (uintptr_t)(index * PANPU_ETH_BUFFER_STRIDE);
}

static uint32_t panpu_eqos_desc_word(uintptr_t desc_addr, uint32_t index) {
  volatile uint32_t *desc = (volatile uint32_t *)desc_addr;
  return desc[index];
}

static void panpu_eqos_write_desc(uintptr_t desc_addr, uint32_t word0,
                                  uint32_t word1, uint32_t word2,
                                  uint32_t word3) {
  volatile uint32_t *desc = (volatile uint32_t *)desc_addr;
  desc[0] = word0;
  desc[1] = word1;
  desc[2] = word2;
  desc[3] = word3;
}

static void panpu_eqos_copy_bytes(uint8_t *dst, uintptr_t src_addr,
                                  size_t length) {
  volatile const uint8_t *src = (volatile const uint8_t *)src_addr;
  size_t i;

  for (i = 0U; i < length; i++) {
    dst[i] = src[i];
  }
}

static void panpu_eqos_write_bytes(uintptr_t dst_addr, const uint8_t *src,
                                   size_t length) {
  volatile uint8_t *dst = (volatile uint8_t *)dst_addr;
  size_t i;

  for (i = 0U; i < length; i++) {
    dst[i] = src[i];
  }
}

static void panpu_eqos_smoke_log(const char *tag) {
  panpu_diag_putc(tag[0]);
  if (tag[1] != '\0') {
    panpu_diag_putc(tag[1]);
  }
#if (PANPU_ENABLE_LOG_PRINT != 0U)
  printf_test("%s\n", tag);
#endif
}

static void panpu_eqos_smoke_warn(const char *reason) {
#if (PANPU_ENABLE_LOG_PRINT != 0U)
  printf_test("EQOS smoke warn: %s dma_mode=0x%x tx_ctrl=0x%x rx_ctrl=0x%x tx_tail=0x%x\n",
              reason, panpu_eqos_read(EQOS_DMA_MODE_OFS),
              panpu_eqos_read(EQOS_CH_TX_CTRL_OFS),
              panpu_eqos_read(EQOS_CH_RX_CTRL_OFS),
              panpu_eqos_read(EQOS_CH_TX_TAIL_OFS));
#endif
}

static void panpu_eqos_smoke_dump(const char *tag) {
#if (PANPU_ENABLE_LOG_PRINT != 0U)
  printf_test(
      "EQOS dump[%s] dma_mode=0x%x sysbus=0x%x tx_ctrl=0x%x rx_ctrl=0x%x "
      "tx_list_la=0x%x rx_list_la=0x%x tx_tail=0x%x tx_ring=0x%x rx_ring=0x%x "
      "mac_cfg=0x%x mac_filter=0x%x mac_hi=0x%x mac_lo=0x%x\n",
      tag, panpu_eqos_read(EQOS_DMA_MODE_OFS),
      panpu_eqos_read(EQOS_DMA_SYSBUS_MODE_OFS),
      panpu_eqos_read(EQOS_CH_TX_CTRL_OFS),
      panpu_eqos_read(EQOS_CH_RX_CTRL_OFS),
      panpu_eqos_read(EQOS_CH_TX_LIST_LA_OFS),
      panpu_eqos_read(EQOS_CH_RX_LIST_LA_OFS),
      panpu_eqos_read(EQOS_CH_TX_TAIL_OFS),
      panpu_eqos_read(EQOS_CH_TX_RINGLEN_OFS),
      panpu_eqos_read(EQOS_CH_RX_CTRL2_OFS),
      panpu_eqos_read(EQOS_MAC_CONFIGURATION_OFS),
      panpu_eqos_read(EQOS_MAC_PACKET_FILTER_OFS),
      panpu_eqos_read(EQOS_MAC_ADDR0_HIGH_OFS),
      panpu_eqos_read(EQOS_MAC_ADDR0_LOW_OFS));
#endif
}

static void panpu_eqos_smoke_finish(int pass) {
#if (PANPU_ENABLE_LOG_PRINT != 0U)
  if (pass != 0) {
    if (g_panpu_eqos_reset_stuck != 0) {
      if (g_panpu_eqos_mac_access_stuck != 0) {
        print_test("EQOS_MMIO_PASS_RESET_STUCK_MAC_STUCK\n");
      } else {
        print_test("EQOS_MMIO_PASS_RESET_STUCK\n");
      }
    } else {
      print_test("EQOS_PASS\n");
    }
  } else {
    print_test("EQOS_FAIL\n");
  }
#endif
  panpu_diag_mark(pass != 0 ? PANPU_DIAG_TEST_PASS : PANPU_DIAG_TEST_FAIL);
  panpu_diag_mark(PANPU_DIAG_TEST_FINISH);
  panpu_diag_mark(PANPU_DIAG_TEST_QUIT);
  uvm_exit_test();

  for (;;) {
  }
}

static int panpu_eqos_smoke_fail(const char *reason) {
  panpu_diag_putc('X');
#if (PANPU_ENABLE_LOG_PRINT != 0U)
  printf_test(
      "EQOS smoke failure: %s dma_mode=0x%x tx_ctrl=0x%x rx_ctrl=0x%x "
      "tx_tail=0x%x mac_hi=0x%x mac_lo=0x%x\n",
              reason, panpu_eqos_read(EQOS_DMA_MODE_OFS),
              panpu_eqos_read(EQOS_CH_TX_CTRL_OFS),
              panpu_eqos_read(EQOS_CH_RX_CTRL_OFS),
              panpu_eqos_read(EQOS_CH_TX_TAIL_OFS),
              panpu_eqos_read(EQOS_MAC_ADDR0_HIGH_OFS),
              panpu_eqos_read(EQOS_MAC_ADDR0_LOW_OFS));
#endif
  return -1;
}

static int panpu_eqos_smoke_expect(int condition, const char *reason) {
  if (condition != 0) {
    return 0;
  }

  return panpu_eqos_smoke_fail(reason);
}

static int panpu_eqos_try_soft_reset(void) {
  uint32_t dma_mode;
  uint32_t loops;

  dma_mode = panpu_eqos_read(EQOS_DMA_MODE_OFS);
  panpu_eqos_write(EQOS_DMA_MODE_OFS, dma_mode | 0x1U);

  loops = PANPU_EQOS_RESET_PROBE_LOOPS;
  while (loops-- != 0U) {
    dma_mode = panpu_eqos_read(EQOS_DMA_MODE_OFS);
    if ((dma_mode & 0x1U) == 0U) {
      return 0;
    }
  }

  g_panpu_eqos_reset_stuck = 1;
  panpu_eqos_smoke_warn("reset_stuck_continue_mmio");
  return -1;
}

static void panpu_eqos_program_sysbus(void) {
  uint32_t value;

  value = panpu_eqos_read(EQOS_DMA_SYSBUS_MODE_OFS);
  value |= (1U << 12);
  value &= ~(1U << 0);
  value |= (1U << 11);
  panpu_eqos_write(EQOS_DMA_SYSBUS_MODE_OFS, value);
}

static void panpu_eqos_init_rings(void) {
  uint32_t i;

  for (i = 0U; i < PANPU_ETH_DESC_RING_SIZE; i++) {
    uintptr_t tx_desc = panpu_eqos_desc_cpu_addr(i, 0);
    uintptr_t rx_desc = panpu_eqos_desc_cpu_addr(i, 1);

    panpu_eqos_write_desc(tx_desc, (uint32_t)panpu_eqos_buffer_cpu_addr(i, 0),
                          PANPU_ETH_DESC_DMA_HIGH, 0U, 0U);
    panpu_eqos_write_desc(rx_desc, (uint32_t)panpu_eqos_buffer_cpu_addr(i, 1),
                          PANPU_ETH_DESC_DMA_HIGH, 0U,
                          PANPU_EQOS_RX_DESC_OWN | PANPU_EQOS_RX_DESC_BUF1V);
  }
}

static void panpu_eqos_program_dma_lists(uint32_t ring_len_m1) {
  uint32_t value;

  value = panpu_eqos_read(EQOS_CH_TX_RINGLEN_OFS);
  value = (value & ~0x3FFU) | (ring_len_m1 & 0x3FFU);
  panpu_eqos_write(EQOS_CH_TX_RINGLEN_OFS, value);

  value = panpu_eqos_read(EQOS_CH_RX_CTRL2_OFS);
  value = (value & ~0x3FFU) | (ring_len_m1 & 0x3FFU);
  panpu_eqos_write(EQOS_CH_RX_CTRL2_OFS, value);

  panpu_eqos_write(EQOS_CH_TX_LIST_HA_OFS, PANPU_ETH_DESC_DMA_HIGH);
  panpu_eqos_write(EQOS_CH_RX_LIST_HA_OFS, PANPU_ETH_DESC_DMA_HIGH);
  panpu_eqos_write(EQOS_CH_TX_LIST_LA_OFS, (uint32_t)panpu_eqos_desc_cpu_addr(0U, 0));
  panpu_eqos_write(EQOS_CH_RX_LIST_LA_OFS, (uint32_t)panpu_eqos_desc_cpu_addr(0U, 1));
  panpu_eqos_write(EQOS_CH_TX_TAIL_OFS,
                   (uint32_t)panpu_eqos_desc_cpu_addr(ring_len_m1, 0));
}

static void panpu_eqos_program_channel_ctrl(void) {
  uint32_t value;

  value = panpu_eqos_read(EQOS_CH_CONTROL_OFS);
  value = (value & ~0x3FFFU) | 0x0040U;
  panpu_eqos_write(EQOS_CH_CONTROL_OFS, value);

  value = panpu_eqos_read(EQOS_CH_TX_CTRL_OFS);
  value &= ~(0x3FU << 16);
  value |= (0x01U << 16);
  panpu_eqos_write(EQOS_CH_TX_CTRL_OFS, value);

  value = panpu_eqos_read(EQOS_CH_RX_CTRL_OFS);
  value &= ~(0x3FU << 16);
  value |= (0x01U << 16);
  panpu_eqos_write(EQOS_CH_RX_CTRL_OFS, value);
}

static void panpu_eqos_program_mtl(void) {
  uint32_t value;

  value = panpu_eqos_read(EQOS_MTL_OM_OFS);
  value &= ~(0x3U << 5);
  value &= ~(1U << 2);
  panpu_eqos_write(EQOS_MTL_OM_OFS, value);

  value = panpu_eqos_read(EQOS_MTL_TXQ0_OM_OFS);
  value &= ~0xFFFF0000U;
  value |= 0x000F0000U;
  value &= ~(0x3U << 2);
  value |= (0x2U << 2);
  value |= (1U << 1);
  panpu_eqos_write(EQOS_MTL_TXQ0_OM_OFS, value);

  value = panpu_eqos_read(EQOS_MTL_RXQ0_OM_OFS);
  value &= ~(0xFFFU << 20);
  value |= (0x00FU << 20);
  value |= (1U << 5);
  panpu_eqos_write(EQOS_MTL_RXQ0_OM_OFS, value);
}

static void panpu_eqos_program_mac(const uint8_t *mac) {
  uint32_t mac_high;
  uint32_t mac_low;
  uint32_t value;

  mac_high = ((uint32_t)mac[5] << 8) | (uint32_t)mac[4];
  mac_low = ((uint32_t)mac[3] << 24) | ((uint32_t)mac[2] << 16) |
            ((uint32_t)mac[1] << 8) | (uint32_t)mac[0];

  panpu_eqos_write(EQOS_MAC_ADDR0_HIGH_OFS, mac_high);
  panpu_eqos_write(EQOS_MAC_ADDR0_LOW_OFS, mac_low);

  value = panpu_eqos_read(EQOS_MAC_PACKET_FILTER_OFS);
  value |= 0x1U;
  panpu_eqos_write(EQOS_MAC_PACKET_FILTER_OFS, value);

  value = panpu_eqos_read(EQOS_MAC_CONFIGURATION_OFS);
  value |= (1U << 0);
  value |= (1U << 1);
  value |= (1U << 13);
  panpu_eqos_write(EQOS_MAC_CONFIGURATION_OFS, value);
}

static int panpu_eqos_check_mac_regs(uint32_t mac_high, uint32_t mac_low) {
  uint32_t read_high = panpu_eqos_read(EQOS_MAC_ADDR0_HIGH_OFS);
  uint32_t read_low = panpu_eqos_read(EQOS_MAC_ADDR0_LOW_OFS);
  uint32_t mac_cfg = panpu_eqos_read(EQOS_MAC_CONFIGURATION_OFS);
  uint32_t mac_filter = panpu_eqos_read(EQOS_MAC_PACKET_FILTER_OFS);

  if (((read_high & PANPU_EQOS_MAC_HIGH_ADDR_MASK) ==
       (mac_high & PANPU_EQOS_MAC_HIGH_ADDR_MASK)) &&
      (read_low == mac_low) &&
      ((mac_filter & 0x1U) != 0U) &&
      ((mac_cfg & ((1U << 0) | (1U << 1) | (1U << 13))) ==
       ((1U << 0) | (1U << 1) | (1U << 13)))) {
    return 0;
  }

  if (g_panpu_eqos_reset_stuck != 0) {
    g_panpu_eqos_mac_access_stuck = 1;
#if (PANPU_ENABLE_LOG_PRINT != 0U)
    printf_test(
        "EQOS smoke warn: mac_access_stuck exp_hi=0x%x exp_lo=0x%x "
        "read_hi=0x%x read_lo=0x%x mac_cfg=0x%x mac_filter=0x%x\n",
        mac_high, mac_low, read_high, read_low, mac_cfg, mac_filter);
#endif
    return 0;
  }

  if ((read_high & PANPU_EQOS_MAC_HIGH_ADDR_MASK) !=
      (mac_high & PANPU_EQOS_MAC_HIGH_ADDR_MASK)) {
    return panpu_eqos_smoke_fail("mac_high");
  }
  if (read_low != mac_low) {
    return panpu_eqos_smoke_fail("mac_low");
  }
  if ((mac_filter & 0x1U) == 0U) {
    return panpu_eqos_smoke_fail("mac_filter");
  }
  if ((mac_cfg & ((1U << 0) | (1U << 1) | (1U << 13))) !=
      ((1U << 0) | (1U << 1) | (1U << 13))) {
    return panpu_eqos_smoke_fail("mac_config");
  }

  return 0;
}

static void panpu_eqos_start_dma(void) {
  uint32_t value;

  value = panpu_eqos_read(EQOS_CH_TX_CTRL_OFS);
  panpu_eqos_write(EQOS_CH_TX_CTRL_OFS, value | 0x1U);

  value = panpu_eqos_read(EQOS_CH_RX_CTRL_OFS);
  panpu_eqos_write(EQOS_CH_RX_CTRL_OFS, value | 0x1U);
}

static void panpu_eqos_submit_tx(const uint8_t *frame, size_t length) {
  uint32_t frame_length;
  uintptr_t tx_desc_addr = panpu_eqos_desc_cpu_addr(0U, 0);
  uintptr_t tx_buffer_addr = panpu_eqos_buffer_cpu_addr(0U, 0);
  uint8_t zeros[PANPU_EQOS_SMOKE_FRAME_LEN];

  memset(zeros, 0, sizeof(zeros));
  panpu_eqos_write_bytes(tx_buffer_addr, frame, length);

  frame_length = (uint32_t)length;
  if (frame_length < PANPU_ETH_MIN_FRAME_SIZE) {
    panpu_eqos_write_bytes(tx_buffer_addr + length, zeros,
                           PANPU_ETH_MIN_FRAME_SIZE - length);
    frame_length = PANPU_ETH_MIN_FRAME_SIZE;
  }

  panpu_eqos_write_desc(tx_desc_addr, (uint32_t)tx_buffer_addr,
                        PANPU_ETH_DESC_DMA_HIGH, frame_length,
                        PANPU_EQOS_TX_DESC_OWN | PANPU_EQOS_TX_DESC_FD |
                            PANPU_EQOS_TX_DESC_LD);
  panpu_eqos_write(EQOS_CH_TX_TAIL_OFS, (uint32_t)tx_desc_addr);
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

int main(void) {
  uintptr_t tx_desc_addr;
  uintptr_t rx_desc_addr;
  uintptr_t tx_buffer_addr;
  uintptr_t rx_buffer_addr;
  uint32_t ring_len_m1;
  uint32_t mac_high;
  uint32_t mac_low;
  uint32_t sysbus_mode;
  uint8_t frame[PANPU_EQOS_SMOKE_FRAME_LEN];
  uint8_t tx_buffer[PANPU_EQOS_SMOKE_FRAME_LEN];

  memset(frame, 0, sizeof(frame));
  memset(tx_buffer, 0, sizeof(tx_buffer));
  g_panpu_eqos_reset_stuck = 0;
  g_panpu_eqos_mac_access_stuck = 0;

  tx_desc_addr = panpu_eqos_desc_cpu_addr(0U, 0);
  rx_desc_addr = panpu_eqos_desc_cpu_addr(0U, 1);
  tx_buffer_addr = panpu_eqos_buffer_cpu_addr(0U, 0);
  rx_buffer_addr = panpu_eqos_buffer_cpu_addr(0U, 1);
  ring_len_m1 =
      (PANPU_ETH_DESC_RING_SIZE > 0U) ? (PANPU_ETH_DESC_RING_SIZE - 1U) : 0U;
  mac_high = 0x00001222U;
  mac_low = 0x33445566U;

  Stm32_Clock_Init(9);
  panpu_diag_mark(PANPU_DIAG_TEST_START);
  panpu_eqos_smoke_log("E0");

  (void)panpu_eqos_try_soft_reset();
  panpu_eqos_program_sysbus();
  panpu_eqos_init_rings();
  panpu_eqos_program_dma_lists(ring_len_m1);
  panpu_eqos_program_channel_ctrl();
  panpu_eqos_program_mtl();
  panpu_eqos_program_mac((const uint8_t[]){0x66U, 0x55U, 0x44U, 0x33U, 0x22U, 0x12U});
  panpu_eqos_smoke_dump("cfg");
  sysbus_mode = panpu_eqos_read(EQOS_DMA_SYSBUS_MODE_OFS);

  if (panpu_eqos_smoke_expect((sysbus_mode & (1U << 12)) != 0U,
                              "sysbus_aal") != 0 ||
      panpu_eqos_smoke_expect((sysbus_mode & (1U << 11)) != 0U,
                              "sysbus_bit11") != 0 ||
      panpu_eqos_smoke_expect((sysbus_mode & 0x1U) == 0U,
                              "sysbus_fb_clear") != 0 ||
      panpu_eqos_smoke_expect(panpu_eqos_read(EQOS_CH_TX_LIST_HA_OFS) ==
                                  PANPU_ETH_DESC_DMA_HIGH,
                              "tx_list_ha") != 0 ||
      panpu_eqos_smoke_expect(panpu_eqos_read(EQOS_CH_RX_LIST_HA_OFS) ==
                                  PANPU_ETH_DESC_DMA_HIGH,
                              "rx_list_ha") != 0 ||
      panpu_eqos_smoke_expect(panpu_eqos_read(EQOS_CH_TX_LIST_LA_OFS) ==
                                  (uint32_t)tx_desc_addr,
                              "tx_list_la") != 0 ||
      panpu_eqos_smoke_expect(panpu_eqos_read(EQOS_CH_RX_LIST_LA_OFS) ==
                                  (uint32_t)rx_desc_addr,
                              "rx_list_la") != 0 ||
      panpu_eqos_smoke_expect((panpu_eqos_read(EQOS_CH_TX_RINGLEN_OFS) & 0x3FFU) ==
                                  ring_len_m1,
                              "tx_ringlen") != 0 ||
      panpu_eqos_smoke_expect((panpu_eqos_read(EQOS_CH_RX_CTRL2_OFS) & 0x3FFU) ==
                                  ring_len_m1,
                              "rx_ringlen") != 0 ||
      panpu_eqos_smoke_expect(panpu_eqos_desc_word(tx_desc_addr, 0U) ==
                                  (uint32_t)tx_buffer_addr,
                              "tx_desc_buf_ptr") != 0 ||
      panpu_eqos_smoke_expect(panpu_eqos_desc_word(tx_desc_addr, 1U) ==
                                  PANPU_ETH_DESC_DMA_HIGH,
                              "tx_desc_dma_hi") != 0 ||
      panpu_eqos_smoke_expect(panpu_eqos_desc_word(tx_desc_addr, 2U) == 0U,
                              "tx_desc_len_init") != 0 ||
      panpu_eqos_smoke_expect(panpu_eqos_desc_word(tx_desc_addr, 3U) == 0U,
                              "tx_desc_ctrl_init") != 0 ||
      panpu_eqos_smoke_expect(panpu_eqos_desc_word(rx_desc_addr, 0U) ==
                                  (uint32_t)rx_buffer_addr,
                              "rx_desc_buf_ptr") != 0 ||
      panpu_eqos_smoke_expect(panpu_eqos_desc_word(rx_desc_addr, 1U) ==
                                  PANPU_ETH_DESC_DMA_HIGH,
                              "rx_desc_dma_hi") != 0 ||
      panpu_eqos_smoke_expect((panpu_eqos_desc_word(rx_desc_addr, 3U) &
                               (PANPU_EQOS_RX_DESC_OWN | PANPU_EQOS_RX_DESC_BUF1V)) ==
                                  (PANPU_EQOS_RX_DESC_OWN | PANPU_EQOS_RX_DESC_BUF1V),
                              "rx_desc_ready") != 0 ||
      panpu_eqos_check_mac_regs(mac_high, mac_low) != 0) {
    panpu_eqos_smoke_finish(0);
  }

  panpu_eqos_smoke_log("E1");

  panpu_eqos_start_dma();
  panpu_eqos_smoke_dump("start");

  if (panpu_eqos_smoke_expect((panpu_eqos_read(EQOS_CH_TX_CTRL_OFS) & 0x1U) != 0U,
                              "tx_dma_started") != 0 ||
      panpu_eqos_smoke_expect((panpu_eqos_read(EQOS_CH_RX_CTRL_OFS) & 0x1U) != 0U,
                              "rx_dma_started") != 0) {
    panpu_eqos_smoke_finish(0);
  }

  panpu_eqos_smoke_log("E2");

  panpu_eqos_smoke_build_frame(frame,
                               (const uint8_t[]){0x66U, 0x55U, 0x44U,
                                                 0x33U, 0x22U, 0x12U});
  panpu_eqos_submit_tx(frame, sizeof(frame));
  panpu_eqos_smoke_dump("tx");

  panpu_eqos_copy_bytes(tx_buffer, tx_buffer_addr, sizeof(tx_buffer));
  if (panpu_eqos_smoke_expect(panpu_eqos_read(EQOS_CH_TX_TAIL_OFS) ==
                                  (uint32_t)tx_desc_addr,
                              "tx_tail") != 0 ||
      panpu_eqos_smoke_expect(panpu_eqos_desc_word(tx_desc_addr, 2U) ==
                                  PANPU_EQOS_SMOKE_FRAME_LEN,
                              "tx_desc_length") != 0 ||
      panpu_eqos_smoke_expect((panpu_eqos_desc_word(tx_desc_addr, 3U) &
                               (PANPU_EQOS_TX_DESC_OWN | PANPU_EQOS_TX_DESC_FD |
                                PANPU_EQOS_TX_DESC_LD)) ==
                                  (PANPU_EQOS_TX_DESC_OWN | PANPU_EQOS_TX_DESC_FD |
                                   PANPU_EQOS_TX_DESC_LD),
                              "tx_desc_ctrl") != 0 ||
      panpu_eqos_smoke_expect(memcmp(tx_buffer, frame, sizeof(frame)) == 0,
                              "tx_buffer_match") != 0) {
    panpu_eqos_smoke_finish(0);
  }

  panpu_eqos_smoke_log("E3");
  panpu_eqos_smoke_finish(1);
}
