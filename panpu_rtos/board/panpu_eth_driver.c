#include "panpu_eth_driver.h"

#include <string.h>

static panpu_eth_driver_t *g_panpu_eth_driver = NULL;

int panpu_eth_driver_init(panpu_eth_driver_t *driver,
                          const panpu_eth_init_t *config) {
  if ((driver == NULL) || (config == NULL)) {
    return -1;
  }

  memset(driver, 0, sizeof(*driver));
  memcpy(driver->mac, config->mac, sizeof(driver->mac));
  driver->rx_buffer_size = config->rx_buffer_size;
  g_panpu_eth_driver = driver;

  if (panpu_eth_board_init(config) != 0) {
    driver->hw_ready = false;
    return -1;
  }

  driver->hw_ready = true;
  return 0;
}

void panpu_eth_driver_deinit(panpu_eth_driver_t *driver) {
  if (driver == NULL) {
    return;
  }

  if (driver->hw_ready) {
    panpu_eth_board_deinit();
  }

  memset(driver, 0, sizeof(*driver));
  if (g_panpu_eth_driver == driver) {
    g_panpu_eth_driver = NULL;
  }
}

int panpu_eth_driver_start(panpu_eth_driver_t *driver) {
  if ((driver == NULL) || !driver->hw_ready) {
    return -1;
  }

  if (driver->started) {
    return 0;
  }

  if (panpu_eth_board_start() != 0) {
    return -1;
  }

  driver->started = true;
  return 0;
}

void panpu_eth_driver_stop(panpu_eth_driver_t *driver) {
  if ((driver == NULL) || !driver->hw_ready) {
    return;
  }

  panpu_eth_board_stop();
  driver->started = false;
}

bool panpu_eth_driver_hw_ready(const panpu_eth_driver_t *driver) {
  return (driver != NULL) && driver->hw_ready;
}

panpu_eth_link_state_t panpu_eth_driver_get_link(panpu_eth_driver_t *driver) {
  if ((driver == NULL) || !driver->hw_ready || !driver->started) {
    return PANPU_ETH_LINK_DOWN;
  }

  return panpu_eth_board_get_link();
}

const char *panpu_eth_link_state_name(panpu_eth_link_state_t state) {
  switch (state) {
  case PANPU_ETH_LINK_10M_HALF:
    return "10M half-duplex";
  case PANPU_ETH_LINK_10M_FULL:
    return "10M full-duplex";
  case PANPU_ETH_LINK_100M_HALF:
    return "100M half-duplex";
  case PANPU_ETH_LINK_100M_FULL:
    return "100M full-duplex";
  case PANPU_ETH_LINK_1G_FULL:
    return "1G full-duplex";
  case PANPU_ETH_LINK_DOWN:
  default:
    return "down";
  }
}

int panpu_eth_driver_output(panpu_eth_driver_t *driver, const void *payload,
                            size_t length) {
  if ((driver == NULL) || !driver->hw_ready || !driver->started ||
      (payload == NULL) || (length == 0U)) {
    return -1;
  }

  return panpu_eth_board_output(payload, length);
}

int panpu_eth_driver_input(panpu_eth_driver_t *driver, uint8_t *buffer,
                           size_t capacity, size_t *out_length) {
  if ((out_length == NULL) || (driver == NULL) || !driver->hw_ready ||
      !driver->started || (buffer == NULL) || (capacity == 0U)) {
    return -1;
  }

  return panpu_eth_board_input(buffer, capacity, out_length);
}

void panpu_eth_driver_irq_handler(void) {
  if (g_panpu_eth_driver == NULL) {
    return;
  }

  panpu_eth_board_irq_handler();
}

#ifndef PANPU_ETH_EXTERNAL_BOARD_IMPL
__attribute__((weak)) int panpu_eth_board_init(const panpu_eth_init_t *config) {
  (void)config;
  return -1;
}

__attribute__((weak)) void panpu_eth_board_deinit(void) {}

__attribute__((weak)) int panpu_eth_board_start(void) { return -1; }

__attribute__((weak)) void panpu_eth_board_stop(void) {}

__attribute__((weak)) panpu_eth_link_state_t panpu_eth_board_get_link(void) {
  return PANPU_ETH_LINK_DOWN;
}

__attribute__((weak)) int panpu_eth_board_output(const void *payload,
                                                 size_t length) {
  (void)payload;
  (void)length;
  return -1;
}

__attribute__((weak)) int panpu_eth_board_input(uint8_t *buffer, size_t capacity,
                                                size_t *out_length) {
  (void)buffer;
  (void)capacity;
  *out_length = 0U;
  return 1;
}

__attribute__((weak)) void panpu_eth_board_irq_handler(void) {}
#endif
