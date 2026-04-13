#include <stdint.h>

#include "sys.h"
#include "uvm_test_lib.h"

#ifndef PANPU_EQOS_BASE
#define PANPU_EQOS_BASE 0x40050000UL
#endif

#define EQOS_MAC_CONFIGURATION_OFS 0x00000000U
#define EQOS_MAC_PACKET_FILTER_OFS 0x00000008U
#define EQOS_MAC_ADDR0_HIGH_OFS    0x00000300U
#define EQOS_MAC_ADDR0_LOW_OFS     0x00000304U
#define EQOS_DMA_MODE_OFS          0x00001000U
#define EQOS_DMA_SYSBUS_MODE_OFS   0x00001004U

#define PANPU_EQOS_MAC_HIGH_MASK   0x0000FFFFU

static inline volatile uint32_t *panpu_eqos_reg(uint32_t offset) {
  return (volatile uint32_t *)(uintptr_t)(PANPU_EQOS_BASE + offset);
}

static inline uint32_t panpu_eqos_read(uint32_t offset) {
  return *panpu_eqos_reg(offset);
}

static inline void panpu_eqos_write(uint32_t offset, uint32_t value) {
  *panpu_eqos_reg(offset) = value;
}

static void panpu_eqos_finish(int pass) {
  if (pass != 0) {
    print_test("EQOS_APB_RW_PASS\n");
  } else {
    print_test("EQOS_APB_RW_FAIL\n");
  }

  uvm_exit_test();
  for (;;) {
  }
}

static int panpu_eqos_fail(const char *step, uint32_t offset, uint32_t expect,
                           uint32_t got, uint32_t mask) {
  printf_test(
      "EQOS APB failure: %s addr=0x%x expect=0x%x got=0x%x mask=0x%x\n", step,
      (uint32_t)(PANPU_EQOS_BASE + offset), expect, got, mask);
  return -1;
}

static void panpu_eqos_log_read(const char *tag, uint32_t offset,
                                uint32_t value) {
  printf_test("EQOS APB read[%s] addr=0x%x val=0x%x\n", tag,
              (uint32_t)(PANPU_EQOS_BASE + offset), value);
}

static void panpu_eqos_log_write(const char *tag, uint32_t offset,
                                 uint32_t value, uint32_t readback) {
  printf_test("EQOS APB write[%s] addr=0x%x write=0x%x read=0x%x\n", tag,
              (uint32_t)(PANPU_EQOS_BASE + offset), value, readback);
}

static int panpu_eqos_toggle_mask(const char *tag, uint32_t offset,
                                  uint32_t mask) {
  uint32_t original;
  uint32_t expected;
  uint32_t readback;
  uint32_t i;

  original = panpu_eqos_read(offset);
  panpu_eqos_log_read(tag, offset, original);

  for (i = 0U; i < 4U; i++) {
    expected = (original & ~mask) | ((i & 0x1U) != 0U ? mask : 0U);
    panpu_eqos_write(offset, expected);
    readback = panpu_eqos_read(offset);
    panpu_eqos_log_write(tag, offset, expected, readback);
    if ((readback & mask) != (expected & mask)) {
      return panpu_eqos_fail(tag, offset, expected, readback, mask);
    }
  }

  panpu_eqos_write(offset, original);
  readback = panpu_eqos_read(offset);
  panpu_eqos_log_write("restore", offset, original, readback);
  if ((readback & mask) != (original & mask)) {
    return panpu_eqos_fail("restore", offset, original, readback, mask);
  }

  return 0;
}

static int panpu_eqos_write_full(const char *tag, uint32_t offset,
                                 uint32_t value) {
  uint32_t original;
  uint32_t readback;

  original = panpu_eqos_read(offset);
  panpu_eqos_log_read(tag, offset, original);

  panpu_eqos_write(offset, value);
  readback = panpu_eqos_read(offset);
  panpu_eqos_log_write(tag, offset, value, readback);
  if (readback != value) {
    return panpu_eqos_fail(tag, offset, value, readback, 0xFFFFFFFFU);
  }

  panpu_eqos_write(offset, original);
  readback = panpu_eqos_read(offset);
  panpu_eqos_log_write("restore", offset, original, readback);
  if (readback != original) {
    return panpu_eqos_fail("restore", offset, original, readback, 0xFFFFFFFFU);
  }

  return 0;
}

static int panpu_eqos_write_high16(const char *tag, uint32_t offset,
                                   uint32_t low16_value) {
  uint32_t original;
  uint32_t expected;
  uint32_t readback;

  original = panpu_eqos_read(offset);
  panpu_eqos_log_read(tag, offset, original);

  expected = (original & ~PANPU_EQOS_MAC_HIGH_MASK) |
             (low16_value & PANPU_EQOS_MAC_HIGH_MASK);
  panpu_eqos_write(offset, expected);
  readback = panpu_eqos_read(offset);
  panpu_eqos_log_write(tag, offset, expected, readback);
  if ((readback & PANPU_EQOS_MAC_HIGH_MASK) !=
      (expected & PANPU_EQOS_MAC_HIGH_MASK)) {
    return panpu_eqos_fail(tag, offset, expected, readback,
                           PANPU_EQOS_MAC_HIGH_MASK);
  }

  panpu_eqos_write(offset, original);
  readback = panpu_eqos_read(offset);
  panpu_eqos_log_write("restore", offset, original, readback);
  if ((readback & PANPU_EQOS_MAC_HIGH_MASK) !=
      (original & PANPU_EQOS_MAC_HIGH_MASK)) {
    return panpu_eqos_fail("restore", offset, original, readback,
                           PANPU_EQOS_MAC_HIGH_MASK);
  }

  return 0;
}

int main(void) {
  uint32_t dma_mode;
  uint32_t mac_cfg;
  uint32_t packet_filter;
  uint32_t mac_high;
  uint32_t mac_low;
  uint32_t sysbus_mode;

  Stm32_Clock_Init(9);

  print_test("EQOS_APB_RW_BEGIN\n");

  dma_mode = panpu_eqos_read(EQOS_DMA_MODE_OFS);
  mac_cfg = panpu_eqos_read(EQOS_MAC_CONFIGURATION_OFS);
  packet_filter = panpu_eqos_read(EQOS_MAC_PACKET_FILTER_OFS);
  mac_high = panpu_eqos_read(EQOS_MAC_ADDR0_HIGH_OFS);
  mac_low = panpu_eqos_read(EQOS_MAC_ADDR0_LOW_OFS);
  sysbus_mode = panpu_eqos_read(EQOS_DMA_SYSBUS_MODE_OFS);

  printf_test(
      "EQOS APB snapshot dma_mode=0x%x mac_cfg=0x%x packet_filter=0x%x "
      "mac_hi=0x%x mac_lo=0x%x sysbus=0x%x\n",
      dma_mode, mac_cfg, packet_filter, mac_high, mac_low, sysbus_mode);

  if (panpu_eqos_toggle_mask("packet_filter_pr", EQOS_MAC_PACKET_FILTER_OFS,
                             0x1U) != 0 ||
      panpu_eqos_toggle_mask("sysbus_bit11", EQOS_DMA_SYSBUS_MODE_OFS,
                             (1U << 11)) != 0 ||
      panpu_eqos_write_full("mac_addr_low", EQOS_MAC_ADDR0_LOW_OFS,
                            0xA55A3CC3U) != 0 ||
      panpu_eqos_write_high16("mac_addr_high", EQOS_MAC_ADDR0_HIGH_OFS,
                              0x5A5AU) != 0) {
    panpu_eqos_finish(0);
  }

  print_test("EQOS_APB_RW_DONE\n");
  panpu_eqos_finish(1);
  return 0;
}
