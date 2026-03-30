#ifndef PANPU_DIAG_H
#define PANPU_DIAG_H

#include "../../include/sys.h"

#include <stdint.h>

#define PANPU_DIAG_DISPLAY_SHARE_BASE 0x2000bfffU

#define PANPU_DIAG_TEST_QUIT   0x00U
#define PANPU_DIAG_TEST_START  0x80U
#define PANPU_DIAG_TEST_FINISH 0x81U
#define PANPU_DIAG_TEST_FAIL   0x82U
#define PANPU_DIAG_TEST_PASS   0x83U

#ifndef PANPU_DIAG_ENABLE_STAGE_CODES
#define PANPU_DIAG_ENABLE_STAGE_CODES 1U
#endif

#ifndef PANPU_ENABLE_LOG_PRINT
#define PANPU_ENABLE_LOG_PRINT 0U
#endif

#ifndef PANPU_DIAG_ENABLE_AXI_MIRROR
#define PANPU_DIAG_ENABLE_AXI_MIRROR 0U
#endif

#ifndef PANPU_DIAG_AXI_MIRROR_BASE
#define PANPU_DIAG_AXI_MIRROR_BASE 0x40160000U
#endif

static inline void panpu_diag_write_u8(uint8_t value) {
#if (PANPU_DIAG_ENABLE_STAGE_CODES != 0U)
  *(volatile unsigned char *)PANPU_DIAG_DISPLAY_SHARE_BASE =
      (unsigned char)value;

#if (PANPU_DIAG_ENABLE_AXI_MIRROR != 0U)
  *(volatile uint32_t *)PANPU_DIAG_AXI_MIRROR_BASE = (uint32_t)value;
#endif
#else
  (void)value;
#endif
}

static inline void panpu_diag_mark(uint8_t value) { panpu_diag_write_u8(value); }

static inline void panpu_diag_putc(char ch) { panpu_diag_write_u8((uint8_t)ch); }

#endif /* PANPU_DIAG_H */
