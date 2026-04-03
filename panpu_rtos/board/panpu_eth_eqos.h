#ifndef PANPU_ETH_EQOS_H
#define PANPU_ETH_EQOS_H

#include "panpu_eth_driver.h"

#include <stdint.h>

#define PANPU_ETH_EQOS_DEBUG_FRAME_BYTES 64U

typedef struct {
  uint32_t last_stage;
  int last_error;
  uint32_t init_count;
  uint32_t start_count;
  uint32_t tx_submit_count;
  uint32_t tx_complete_count;
  uint32_t rx_poll_count;
  uint32_t last_tx_desc_index;
  uint32_t last_tx_length;
  uint32_t last_tx_desc3;
} panpu_eth_eqos_diag_t;

typedef struct {
  uint8_t initialized;
  uint8_t started;
  uint8_t reserved0;
  uint8_t reserved1;
  panpu_eth_link_state_t link_state;
  uint32_t tx_index;
  uint32_t rx_index;
  uint32_t dma_mode;
  uint32_t dma_sysbus_mode;
  uint32_t tx_ctrl;
  uint32_t rx_ctrl;
  uint32_t tx_ringlen;
  uint32_t rx_ringlen;
  uint32_t tx_list_ha;
  uint32_t tx_list_la;
  uint32_t rx_list_ha;
  uint32_t rx_list_la;
  uint32_t tx_tail;
  uint32_t rx_tail;
  uint32_t mac_config;
  uint32_t mac_filter;
  uint32_t mac_addr_high;
  uint32_t mac_addr_low;
  uintptr_t tx_desc_addr;
  uintptr_t rx_desc_addr;
  uintptr_t tx_buffer_addr;
  uintptr_t rx_buffer_addr;
  uint32_t tx_desc[4];
  uint32_t rx_desc[4];
  uint8_t tx_buffer[PANPU_ETH_EQOS_DEBUG_FRAME_BYTES];
  uint8_t rx_buffer[PANPU_ETH_EQOS_DEBUG_FRAME_BYTES];
} panpu_eth_eqos_debug_snapshot_t;

const panpu_eth_eqos_diag_t *panpu_eth_eqos_diag_get(void);
int panpu_eth_eqos_debug_snapshot(panpu_eth_eqos_debug_snapshot_t *snapshot);

#endif /* PANPU_ETH_EQOS_H */
