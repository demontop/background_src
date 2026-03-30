#ifndef PANPU_ETH_DRIVER_H
#define PANPU_ETH_DRIVER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef enum {
  PANPU_ETH_LINK_DOWN = 0,
  PANPU_ETH_LINK_10M_HALF,
  PANPU_ETH_LINK_10M_FULL,
  PANPU_ETH_LINK_100M_HALF,
  PANPU_ETH_LINK_100M_FULL,
  PANPU_ETH_LINK_1G_FULL
} panpu_eth_link_state_t;

typedef struct {
  uint8_t mac[6];
  size_t rx_buffer_size;
} panpu_eth_init_t;

typedef struct {
  uint8_t mac[6];
  size_t rx_buffer_size;
  bool hw_ready;
  bool started;
} panpu_eth_driver_t;

int panpu_eth_driver_init(panpu_eth_driver_t *driver,
                          const panpu_eth_init_t *config);
void panpu_eth_driver_deinit(panpu_eth_driver_t *driver);

int panpu_eth_driver_start(panpu_eth_driver_t *driver);
void panpu_eth_driver_stop(panpu_eth_driver_t *driver);

bool panpu_eth_driver_hw_ready(const panpu_eth_driver_t *driver);
panpu_eth_link_state_t panpu_eth_driver_get_link(panpu_eth_driver_t *driver);
const char *panpu_eth_link_state_name(panpu_eth_link_state_t state);

int panpu_eth_driver_output(panpu_eth_driver_t *driver, const void *payload,
                            size_t length);
int panpu_eth_driver_input(panpu_eth_driver_t *driver, uint8_t *buffer,
                           size_t capacity, size_t *out_length);
void panpu_eth_driver_irq_handler(void);

/*
 * Optional board overrides.
 * Default weak implementations return "not ready".
 */
int panpu_eth_board_init(const panpu_eth_init_t *config);
void panpu_eth_board_deinit(void);
int panpu_eth_board_start(void);
void panpu_eth_board_stop(void);
panpu_eth_link_state_t panpu_eth_board_get_link(void);
int panpu_eth_board_output(const void *payload, size_t length);
int panpu_eth_board_input(uint8_t *buffer, size_t capacity, size_t *out_length);
void panpu_eth_board_irq_handler(void);

#endif /* PANPU_ETH_DRIVER_H */
