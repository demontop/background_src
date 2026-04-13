#include "panpu_eth_eqos.h"

#include "panpu_diag.h"

#include <string.h>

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

#ifndef PANPU_ETH_LINK_STATE_DEFAULT
#define PANPU_ETH_LINK_STATE_DEFAULT PANPU_ETH_LINK_1G_FULL
#endif

#ifndef PANPU_ETH_TX_WAIT_LOOPS
#define PANPU_ETH_TX_WAIT_LOOPS 100000U
#endif

#ifndef PANPU_ETH_SW_RESET_LOOPS
#define PANPU_ETH_SW_RESET_LOOPS 100000U
#endif

#ifndef PANPU_LWIP_EQOS_USE_SMOKE_INIT
#define PANPU_LWIP_EQOS_USE_SMOKE_INIT 0U
#endif

#ifndef PANPU_ETH_EQOS_ENABLE_EXTENDED_DEBUG
#define PANPU_ETH_EQOS_ENABLE_EXTENDED_DEBUG 1U
#endif

#ifndef PANPU_LWIP_VERBOSE_STAGE_CODES
#define PANPU_LWIP_VERBOSE_STAGE_CODES 0U
#endif

#define EQOS_DMA_MODE_OFS        0x00001000U
#define EQOS_DMA_SYSBUS_MODE_OFS 0x00001004U

#define EQOS_CH_CONTROL_OFS      0x00001100U
#define EQOS_CH_TX_CTRL_OFS      0x00001104U
#define EQOS_CH_RX_CTRL_OFS      0x00001108U
#define EQOS_CH_TX_LIST_HA_OFS   0x00001110U
#define EQOS_CH_TX_LIST_LA_OFS   0x00001114U
#define EQOS_CH_RX_LIST_HA_OFS   0x00001118U
#define EQOS_CH_RX_LIST_LA_OFS   0x0000111CU
#define EQOS_CH_TX_TAIL_OFS      0x00001120U
#define EQOS_CH_RX_TAIL_OFS      0x00001128U
#define EQOS_CH_TX_RINGLEN_OFS   0x0000112CU
#define EQOS_CH_RX_CTRL2_OFS     0x00001130U
#define EQOS_CH_INT_EN_OFS       0x00001134U

#define EQOS_MTL_OM_OFS          0x00000C00U
#define EQOS_MTL_TXQ0_OM_OFS     0x00000D00U
#define EQOS_MTL_RXQ0_OM_OFS     0x00000D30U

#define EQOS_MAC_CONFIGURATION_OFS 0x00000000U
#define EQOS_MAC_PACKET_FILTER_OFS 0x00000008U
#define EQOS_MAC_ADDR0_HIGH_OFS    0x00000300U
#define EQOS_MAC_ADDR0_LOW_OFS     0x00000304U

#define EQOS_DESC_BYTES          16U
#define EQOS_TX_DESC_OWN         0x80000000U
#define EQOS_TX_DESC_FD          0x20000000U
#define EQOS_TX_DESC_LD          0x10000000U
#define EQOS_RX_DESC_OWN         0x80000000U
#define EQOS_RX_DESC_BUF1V       0x01000000U

typedef struct {
  bool initialized;
  bool started;
  panpu_eth_link_state_t link_state;
  uint8_t mac[6];
  uint32_t tx_index;
  uint32_t rx_index;
} panpu_eth_eqos_state_t;

static panpu_eth_eqos_state_t g_panpu_eth_eqos;
static panpu_eth_eqos_diag_t g_panpu_eth_eqos_diag;

static void panpu_eth_eqos_stage(const char *tag) {
#if (PANPU_LWIP_VERBOSE_STAGE_CODES != 0U)
  const char *p = tag;

  while (*p != '\0') {
    panpu_diag_putc(*p);
    p++;
  }
#else
  (void)tag;
#endif
}

static inline void panpu_eth_eqos_diag_stage(uint32_t stage) {
  g_panpu_eth_eqos_diag.last_stage = stage;
}

static inline void panpu_eth_eqos_diag_error(int error) {
  g_panpu_eth_eqos_diag.last_error = error;
}

static inline volatile uint32_t *panpu_eth_eqos_reg(uint32_t offset) {
  return (volatile uint32_t *)(uintptr_t)(PANPU_ETH_EQOS_BASE + offset);
}

static inline uint32_t panpu_eth_eqos_read(uint32_t offset) {
  return *panpu_eth_eqos_reg(offset);
}

static inline void panpu_eth_eqos_write(uint32_t offset, uint32_t value) {
  *panpu_eth_eqos_reg(offset) = value;
}

static inline uintptr_t panpu_eth_eqos_desc_cpu_addr(uint32_t index, int rx) {
  uintptr_t base = (uintptr_t)PANPU_ETH_DESC_LOW_BASE;
  uintptr_t offset;

  if (rx == 0) {
    offset = (uintptr_t)(index * EQOS_DESC_BYTES);
  } else {
    offset =
        (uintptr_t)(PANPU_ETH_DESC_RING_SIZE * EQOS_DESC_BYTES) +
        (uintptr_t)(index * EQOS_DESC_BYTES);
  }

  return base + offset;
}

static inline uintptr_t panpu_eth_eqos_buffer_cpu_addr(uint32_t index, int rx) {
  uintptr_t base = (uintptr_t)PANPU_ETH_DESC_LOW_BASE;
  uintptr_t desc_region_bytes =
      (uintptr_t)(PANPU_ETH_DESC_RING_SIZE * 2U * EQOS_DESC_BYTES);
  uintptr_t tx_region_bytes =
      (uintptr_t)(PANPU_ETH_DESC_RING_SIZE * PANPU_ETH_BUFFER_STRIDE);

  if (rx == 0) {
    return base + desc_region_bytes +
           (uintptr_t)(index * PANPU_ETH_BUFFER_STRIDE);
  }

  return base + desc_region_bytes + tx_region_bytes +
         (uintptr_t)(index * PANPU_ETH_BUFFER_STRIDE);
}

static inline uint32_t panpu_eth_eqos_desc_dma_high(void) {
  return (uint32_t)PANPU_ETH_DESC_DMA_HIGH;
}

static inline uint32_t panpu_eth_eqos_buffer_dma_low(uint32_t index, int rx) {
  return (uint32_t)panpu_eth_eqos_buffer_cpu_addr(index, rx);
}

static inline uint32_t panpu_eth_eqos_desc_dma_low(uint32_t index, int rx) {
  return (uint32_t)panpu_eth_eqos_desc_cpu_addr(index, rx);
}

static inline uint32_t panpu_eth_eqos_tx_desc3(uint32_t length) {
  (void)length;
  return EQOS_TX_DESC_OWN | EQOS_TX_DESC_FD | EQOS_TX_DESC_LD;
}

static void panpu_eth_eqos_copy_bytes(uint8_t *dst, uintptr_t src_addr,
                                      size_t length) {
  volatile const uint8_t *src = (volatile const uint8_t *)src_addr;
  size_t i;

  for (i = 0U; i < length; i++) {
    dst[i] = src[i];
  }
}

static void panpu_eth_eqos_write_desc(uintptr_t desc_addr, uint32_t word0,
                                      uint32_t word1, uint32_t word2,
                                      uint32_t word3) {
  volatile uint32_t *desc = (volatile uint32_t *)desc_addr;
  desc[0] = word0;
  desc[1] = word1;
  desc[2] = word2;
  desc[3] = word3;
}

static uint32_t panpu_eth_eqos_read_desc3(uintptr_t desc_addr) {
  volatile uint32_t *desc = (volatile uint32_t *)desc_addr;
  return desc[3];
}

static void panpu_eth_eqos_init_rings(void) {
  uint32_t i;

  panpu_eth_eqos_diag_stage(0x11U);
  for (i = 0U; i < PANPU_ETH_DESC_RING_SIZE; i++) {
    uintptr_t tx_desc = panpu_eth_eqos_desc_cpu_addr(i, 0);
    uintptr_t rx_desc = panpu_eth_eqos_desc_cpu_addr(i, 1);

    panpu_eth_eqos_write_desc(tx_desc, panpu_eth_eqos_buffer_dma_low(i, 0),
                              panpu_eth_eqos_desc_dma_high(), 0U, 0U);
    panpu_eth_eqos_write_desc(rx_desc, panpu_eth_eqos_buffer_dma_low(i, 1),
                              panpu_eth_eqos_desc_dma_high(), 0U,
                              EQOS_RX_DESC_OWN | EQOS_RX_DESC_BUF1V);
  }
}

static int panpu_eth_eqos_wait_reset_clear(void) {
  uint32_t loops = PANPU_ETH_SW_RESET_LOOPS;

  panpu_eth_eqos_diag_stage(0x12U);
  while (loops-- != 0U) {
    if ((panpu_eth_eqos_read(EQOS_DMA_MODE_OFS) & 0x1U) == 0U) {
      return 0;
    }
  }

  return -2;
}

static int panpu_eth_eqos_reset(void) {
  uint32_t value;

  panpu_eth_eqos_diag_stage(0x10U);
  value = panpu_eth_eqos_read(EQOS_DMA_MODE_OFS);
  value |= 0x1U;
  panpu_eth_eqos_write(EQOS_DMA_MODE_OFS, value);

  return panpu_eth_eqos_wait_reset_clear();
}

static void panpu_eth_eqos_program_sysbus(void) {
  uint32_t value;

  panpu_eth_eqos_diag_stage(0x13U);
  value = panpu_eth_eqos_read(EQOS_DMA_SYSBUS_MODE_OFS);
  value |= (1U << 12);
  value &= ~(1U << 0);
  value |= (1U << 11);
  panpu_eth_eqos_write(EQOS_DMA_SYSBUS_MODE_OFS, value);
}

static void panpu_eth_eqos_program_dma_lists(void) {
  uint32_t ring_len_m1 =
      (PANPU_ETH_DESC_RING_SIZE > 0U) ? (PANPU_ETH_DESC_RING_SIZE - 1U) : 0U;
  uint32_t value;

  panpu_eth_eqos_diag_stage(0x14U);

  value = panpu_eth_eqos_read(EQOS_CH_TX_RINGLEN_OFS);
  value = (value & ~0x3FFU) | (ring_len_m1 & 0x3FFU);
  panpu_eth_eqos_write(EQOS_CH_TX_RINGLEN_OFS, value);

  value = panpu_eth_eqos_read(EQOS_CH_RX_CTRL2_OFS);
  value = (value & ~0x3FFU) | (ring_len_m1 & 0x3FFU);
  panpu_eth_eqos_write(EQOS_CH_RX_CTRL2_OFS, value);

  panpu_eth_eqos_write(EQOS_CH_TX_LIST_HA_OFS, panpu_eth_eqos_desc_dma_high());
  panpu_eth_eqos_write(EQOS_CH_RX_LIST_HA_OFS, panpu_eth_eqos_desc_dma_high());
  panpu_eth_eqos_write(EQOS_CH_TX_LIST_LA_OFS, panpu_eth_eqos_desc_dma_low(0U, 0));
  panpu_eth_eqos_write(EQOS_CH_RX_LIST_LA_OFS, panpu_eth_eqos_desc_dma_low(0U, 1));
  panpu_eth_eqos_write(EQOS_CH_TX_TAIL_OFS,
                       panpu_eth_eqos_desc_dma_low(ring_len_m1, 0));
#if (PANPU_LWIP_EQOS_USE_SMOKE_INIT == 0U)
  panpu_eth_eqos_write(EQOS_CH_RX_TAIL_OFS,
                       panpu_eth_eqos_desc_dma_low(ring_len_m1, 1));
#endif
}

static void panpu_eth_eqos_program_channel_ctrl(void) {
  uint32_t value;

  value = panpu_eth_eqos_read(EQOS_CH_CONTROL_OFS);
  value = (value & ~0x3FFFU) | 0x0040U;
  panpu_eth_eqos_write(EQOS_CH_CONTROL_OFS, value);

  value = panpu_eth_eqos_read(EQOS_CH_TX_CTRL_OFS);
  value &= ~(0x3FU << 16);
  value |= (0x01U << 16);
  panpu_eth_eqos_write(EQOS_CH_TX_CTRL_OFS, value);

  value = panpu_eth_eqos_read(EQOS_CH_RX_CTRL_OFS);
  value &= ~(0x3FU << 16);
  value |= (0x01U << 16);
  panpu_eth_eqos_write(EQOS_CH_RX_CTRL_OFS, value);

#if (PANPU_LWIP_EQOS_USE_SMOKE_INIT == 0U)
  panpu_eth_eqos_write(EQOS_CH_INT_EN_OFS, 0U);
#endif
}

static void panpu_eth_eqos_program_mtl(void) {
  uint32_t value;

  panpu_eth_eqos_diag_stage(0x15U);
  value = panpu_eth_eqos_read(EQOS_MTL_OM_OFS);
  value &= ~(0x3U << 5);
  value &= ~(1U << 2);
  panpu_eth_eqos_write(EQOS_MTL_OM_OFS, value);

  value = panpu_eth_eqos_read(EQOS_MTL_TXQ0_OM_OFS);
  value &= ~0xFFFF0000U;
  value |= 0x000F0000U;
  value &= ~(0x3U << 2);
  value |= (0x2U << 2);
  value |= (1U << 1);
  panpu_eth_eqos_write(EQOS_MTL_TXQ0_OM_OFS, value);

  value = panpu_eth_eqos_read(EQOS_MTL_RXQ0_OM_OFS);
  value &= ~(0xFFFU << 20);
  value |= (0x00FU << 20);
  value |= (1U << 5);
  panpu_eth_eqos_write(EQOS_MTL_RXQ0_OM_OFS, value);
}

static void panpu_eth_eqos_program_mac(const uint8_t *mac) {
  uint32_t mac_high;
  uint32_t mac_low;
  uint32_t value;

  panpu_eth_eqos_diag_stage(0x16U);
  mac_high = ((uint32_t)mac[5] << 8) | (uint32_t)mac[4];
  mac_low = ((uint32_t)mac[3] << 24) | ((uint32_t)mac[2] << 16) |
            ((uint32_t)mac[1] << 8) | (uint32_t)mac[0];

  panpu_eth_eqos_write(EQOS_MAC_ADDR0_HIGH_OFS, mac_high);
  panpu_eth_eqos_write(EQOS_MAC_ADDR0_LOW_OFS, mac_low);

  value = panpu_eth_eqos_read(EQOS_MAC_PACKET_FILTER_OFS);
  value |= 0x1U;
  panpu_eth_eqos_write(EQOS_MAC_PACKET_FILTER_OFS, value);

  value = panpu_eth_eqos_read(EQOS_MAC_CONFIGURATION_OFS);
  value |= (1U << 0);
  value |= (1U << 1);
  value |= (1U << 13);
  panpu_eth_eqos_write(EQOS_MAC_CONFIGURATION_OFS, value);
}

static void panpu_eth_eqos_start_dma(void) {
  uint32_t value;

  panpu_eth_eqos_diag_stage(0x17U);
  value = panpu_eth_eqos_read(EQOS_CH_TX_CTRL_OFS);
  value |= 0x1U;
  panpu_eth_eqos_write(EQOS_CH_TX_CTRL_OFS, value);

  value = panpu_eth_eqos_read(EQOS_CH_RX_CTRL_OFS);
  value |= 0x1U;
  panpu_eth_eqos_write(EQOS_CH_RX_CTRL_OFS, value);
}

static void panpu_eth_eqos_stop_dma(void) {
  uint32_t value;

  value = panpu_eth_eqos_read(EQOS_CH_TX_CTRL_OFS);
  value &= ~0x1U;
  panpu_eth_eqos_write(EQOS_CH_TX_CTRL_OFS, value);

  value = panpu_eth_eqos_read(EQOS_CH_RX_CTRL_OFS);
  value &= ~0x1U;
  panpu_eth_eqos_write(EQOS_CH_RX_CTRL_OFS, value);
}

const panpu_eth_eqos_diag_t *panpu_eth_eqos_diag_get(void) {
  return &g_panpu_eth_eqos_diag;
}

#if (PANPU_ETH_EQOS_ENABLE_EXTENDED_DEBUG != 0U)
int panpu_eth_eqos_debug_snapshot(panpu_eth_eqos_debug_snapshot_t *snapshot) {
  uint32_t tx_sample_index;
  uint32_t rx_sample_index;

  if (snapshot == NULL) {
    return -1;
  }

  memset(snapshot, 0, sizeof(*snapshot));

  snapshot->initialized = g_panpu_eth_eqos.initialized ? 1U : 0U;
  snapshot->started = g_panpu_eth_eqos.started ? 1U : 0U;
  snapshot->link_state = g_panpu_eth_eqos.link_state;
  snapshot->tx_index = g_panpu_eth_eqos.tx_index;
  snapshot->rx_index = g_panpu_eth_eqos.rx_index;
  snapshot->dma_mode = panpu_eth_eqos_read(EQOS_DMA_MODE_OFS);
  snapshot->dma_sysbus_mode = panpu_eth_eqos_read(EQOS_DMA_SYSBUS_MODE_OFS);
  snapshot->tx_ctrl = panpu_eth_eqos_read(EQOS_CH_TX_CTRL_OFS);
  snapshot->rx_ctrl = panpu_eth_eqos_read(EQOS_CH_RX_CTRL_OFS);
  snapshot->tx_ringlen = panpu_eth_eqos_read(EQOS_CH_TX_RINGLEN_OFS);
  snapshot->rx_ringlen = panpu_eth_eqos_read(EQOS_CH_RX_CTRL2_OFS);
  snapshot->tx_list_ha = panpu_eth_eqos_read(EQOS_CH_TX_LIST_HA_OFS);
  snapshot->tx_list_la = panpu_eth_eqos_read(EQOS_CH_TX_LIST_LA_OFS);
  snapshot->rx_list_ha = panpu_eth_eqos_read(EQOS_CH_RX_LIST_HA_OFS);
  snapshot->rx_list_la = panpu_eth_eqos_read(EQOS_CH_RX_LIST_LA_OFS);
  snapshot->tx_tail = panpu_eth_eqos_read(EQOS_CH_TX_TAIL_OFS);
  snapshot->rx_tail = panpu_eth_eqos_read(EQOS_CH_RX_TAIL_OFS);
  snapshot->mac_config = panpu_eth_eqos_read(EQOS_MAC_CONFIGURATION_OFS);
  snapshot->mac_filter = panpu_eth_eqos_read(EQOS_MAC_PACKET_FILTER_OFS);
  snapshot->mac_addr_high = panpu_eth_eqos_read(EQOS_MAC_ADDR0_HIGH_OFS);
  snapshot->mac_addr_low = panpu_eth_eqos_read(EQOS_MAC_ADDR0_LOW_OFS);

  tx_sample_index = g_panpu_eth_eqos_diag.last_tx_desc_index;
  if (tx_sample_index >= PANPU_ETH_DESC_RING_SIZE) {
    tx_sample_index = 0U;
  }
  rx_sample_index = g_panpu_eth_eqos.rx_index;
  if (rx_sample_index >= PANPU_ETH_DESC_RING_SIZE) {
    rx_sample_index = 0U;
  }

  snapshot->tx_desc_addr = panpu_eth_eqos_desc_cpu_addr(tx_sample_index, 0);
  snapshot->rx_desc_addr = panpu_eth_eqos_desc_cpu_addr(rx_sample_index, 1);
  snapshot->tx_buffer_addr = panpu_eth_eqos_buffer_cpu_addr(tx_sample_index, 0);
  snapshot->rx_buffer_addr = panpu_eth_eqos_buffer_cpu_addr(rx_sample_index, 1);

  snapshot->tx_desc[0] = ((volatile uint32_t *)snapshot->tx_desc_addr)[0];
  snapshot->tx_desc[1] = ((volatile uint32_t *)snapshot->tx_desc_addr)[1];
  snapshot->tx_desc[2] = ((volatile uint32_t *)snapshot->tx_desc_addr)[2];
  snapshot->tx_desc[3] = ((volatile uint32_t *)snapshot->tx_desc_addr)[3];
  snapshot->rx_desc[0] = ((volatile uint32_t *)snapshot->rx_desc_addr)[0];
  snapshot->rx_desc[1] = ((volatile uint32_t *)snapshot->rx_desc_addr)[1];
  snapshot->rx_desc[2] = ((volatile uint32_t *)snapshot->rx_desc_addr)[2];
  snapshot->rx_desc[3] = ((volatile uint32_t *)snapshot->rx_desc_addr)[3];

  panpu_eth_eqos_copy_bytes(snapshot->tx_buffer, snapshot->tx_buffer_addr,
                            sizeof(snapshot->tx_buffer));
  panpu_eth_eqos_copy_bytes(snapshot->rx_buffer, snapshot->rx_buffer_addr,
                            sizeof(snapshot->rx_buffer));

  return 0;
}
#endif

int panpu_eth_board_init(const panpu_eth_init_t *config) {
  int rc;

  panpu_eth_eqos_stage("G0");
  if (config == NULL) {
    panpu_eth_eqos_stage("XG");
    panpu_eth_eqos_diag_error(-1);
    return -1;
  }

  memset(&g_panpu_eth_eqos, 0, sizeof(g_panpu_eth_eqos));
  memset(&g_panpu_eth_eqos_diag, 0, sizeof(g_panpu_eth_eqos_diag));
  memcpy(g_panpu_eth_eqos.mac, config->mac, sizeof(g_panpu_eth_eqos.mac));

  g_panpu_eth_eqos_diag.init_count++;
  panpu_eth_eqos_stage("G1");
  rc = panpu_eth_eqos_reset();
  if (rc != 0) {
    panpu_eth_eqos_stage("XR");
    panpu_eth_eqos_diag_error(rc);
    return rc;
  }

  panpu_eth_eqos_stage("G2");
  panpu_eth_eqos_program_sysbus();
  panpu_eth_eqos_stage("G3");
  panpu_eth_eqos_init_rings();
  panpu_eth_eqos_stage("G4");
  panpu_eth_eqos_program_dma_lists();
  panpu_eth_eqos_stage("G5");
  panpu_eth_eqos_program_channel_ctrl();
  panpu_eth_eqos_stage("G6");
  panpu_eth_eqos_program_mtl();
  panpu_eth_eqos_stage("G7");
  panpu_eth_eqos_program_mac(config->mac);
  panpu_eth_eqos_stage("G8");

  g_panpu_eth_eqos.initialized = true;
  g_panpu_eth_eqos.link_state = PANPU_ETH_LINK_STATE_DEFAULT;
  panpu_eth_eqos_diag_error(0);
  panpu_eth_eqos_stage("G9");
  return 0;
}

void panpu_eth_board_deinit(void) {
  panpu_eth_eqos_stop_dma();
  memset(&g_panpu_eth_eqos, 0, sizeof(g_panpu_eth_eqos));
}

int panpu_eth_board_start(void) {
  panpu_eth_eqos_stage("GA");
  if (!g_panpu_eth_eqos.initialized) {
    panpu_eth_eqos_stage("XI");
    panpu_eth_eqos_diag_error(-3);
    return -1;
  }

  panpu_eth_eqos_start_dma();
  panpu_eth_eqos_stage("GB");
  g_panpu_eth_eqos.started = true;
  g_panpu_eth_eqos.link_state = PANPU_ETH_LINK_STATE_DEFAULT;
  g_panpu_eth_eqos_diag.start_count++;
  panpu_eth_eqos_diag_error(0);
  panpu_eth_eqos_stage("GC");
  return 0;
}

void panpu_eth_board_stop(void) {
  panpu_eth_eqos_stop_dma();
  g_panpu_eth_eqos.started = false;
  g_panpu_eth_eqos.link_state = PANPU_ETH_LINK_DOWN;
}

panpu_eth_link_state_t panpu_eth_board_get_link(void) {
  if (!g_panpu_eth_eqos.started) {
    return PANPU_ETH_LINK_DOWN;
  }

  return g_panpu_eth_eqos.link_state;
}

int panpu_eth_board_output(const void *payload, size_t length) {
  uintptr_t buffer_addr;
  uintptr_t desc_addr;
  volatile uint32_t *desc;
  volatile uint8_t *buffer;
  uint32_t tx_index;
  uint32_t wait_loops;
  uint32_t frame_length;

  panpu_eth_eqos_stage("O0");
  if ((payload == NULL) || (length == 0U) || !g_panpu_eth_eqos.started ||
      (length > PANPU_ETH_BUFFER_STRIDE)) {
    panpu_eth_eqos_stage("XO");
    panpu_eth_eqos_diag_error(-4);
    return -1;
  }

  panpu_eth_eqos_stage("O1");
  tx_index = g_panpu_eth_eqos.tx_index;
  desc_addr = panpu_eth_eqos_desc_cpu_addr(tx_index, 0);
  desc = (volatile uint32_t *)desc_addr;
  wait_loops = PANPU_ETH_TX_WAIT_LOOPS;
  while (((desc[3] & EQOS_TX_DESC_OWN) != 0U) && (wait_loops-- != 0U)) {
  }
  if ((desc[3] & EQOS_TX_DESC_OWN) != 0U) {
    panpu_eth_eqos_stage("XW");
    panpu_eth_eqos_diag_error(-5);
    return -1;
  }

  panpu_eth_eqos_stage("O2");
  buffer_addr = panpu_eth_eqos_buffer_cpu_addr(tx_index, 0);
  buffer = (volatile uint8_t *)buffer_addr;
  frame_length = (uint32_t)length;
  if (frame_length < PANPU_ETH_MIN_FRAME_SIZE) {
    frame_length = PANPU_ETH_MIN_FRAME_SIZE;
  }

  memcpy((void *)buffer, payload, length);
  if (frame_length > length) {
    memset((void *)(buffer_addr + length), 0, frame_length - length);
  }

  panpu_eth_eqos_stage("O3");
  panpu_eth_eqos_write_desc(desc_addr,
                            panpu_eth_eqos_buffer_dma_low(tx_index, 0),
                            panpu_eth_eqos_desc_dma_high(), frame_length,
                            panpu_eth_eqos_tx_desc3(frame_length));
  panpu_eth_eqos_stage("O4");
  panpu_eth_eqos_write(EQOS_CH_TX_TAIL_OFS, panpu_eth_eqos_desc_dma_low(tx_index, 0));

  panpu_eth_eqos_stage("O5");
  g_panpu_eth_eqos.tx_index++;
  if (g_panpu_eth_eqos.tx_index >= PANPU_ETH_DESC_RING_SIZE) {
    g_panpu_eth_eqos.tx_index = 0U;
  }

  g_panpu_eth_eqos_diag.tx_submit_count++;
#if (PANPU_ETH_EQOS_ENABLE_EXTENDED_DEBUG != 0U)
  g_panpu_eth_eqos_diag.last_tx_desc_index = tx_index;
  g_panpu_eth_eqos_diag.last_tx_length = frame_length;
  g_panpu_eth_eqos_diag.last_tx_desc3 = panpu_eth_eqos_tx_desc3(frame_length);
#endif
  panpu_eth_eqos_diag_error(0);
  panpu_eth_eqos_stage("O6");
  return 0;
}

int panpu_eth_board_input(uint8_t *buffer, size_t capacity, size_t *out_length) {
  (void)buffer;
  (void)capacity;

  if (out_length == NULL) {
    panpu_eth_eqos_diag_error(-6);
    return -1;
  }

  *out_length = 0U;
  g_panpu_eth_eqos_diag.rx_poll_count++;
  return 1;
}

void panpu_eth_board_irq_handler(void) {}
