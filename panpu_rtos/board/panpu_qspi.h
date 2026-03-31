#ifndef PANPU_QSPI_H
#define PANPU_QSPI_H

#include <stdbool.h>
#include <stdint.h>

#define PANPU_QSPI_OK                  0
#define PANPU_QSPI_ERR_INIT_TIMEOUT    1
#define PANPU_QSPI_ERR_STIG_TIMEOUT    2
#define PANPU_QSPI_ERR_READ_ID         3
#define PANPU_QSPI_ERR_INVALID_ID      4
#define PANPU_QSPI_ERR_READ_STATUS     5
#define PANPU_QSPI_ERR_READ_SAMPLE     6
#define PANPU_QSPI_ERR_FLASH_VTOR      7

typedef struct {
  uint32_t step;
  uint32_t init_rc;
  uint32_t probe_rc;
  uint32_t module_id;
  uint32_t config;
  uint8_t flash_status;
  uint8_t jedec_id[3];
  uint8_t sample_data[8];
} panpu_qspi_diag_t;

void panpu_qspi_board_init(void);
int panpu_qspi_init(void);
int panpu_qspi_probe(void);
int panpu_qspi_flash_boot_validate(void);
bool panpu_qspi_is_ready(void);
const panpu_qspi_diag_t *panpu_qspi_diag_get(void);
uint32_t panpu_qspi_trace_get(void);

#endif /* PANPU_QSPI_H */
