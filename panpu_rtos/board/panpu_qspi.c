#include "panpu_qspi.h"

#include "../../include/cdns_qspi.h"
#include "../../include/sys.h"

#include <string.h>

#define PANPU_QSPI_TIMEOUT_LOOPS       1000000UL
#define PANPU_QSPI_READ_SAMPLE_BYTES   8U
#define PANPU_QSPI_READ_SAMPLE_ADDR    0x00010000UL

#define PANPU_QSPI_FLASH_CMD_READ_ID      0x9FU
#define PANPU_QSPI_FLASH_CMD_READ_STATUS  0x05U
#define PANPU_QSPI_FLASH_CMD_READ_DATA    0x03U
#define PANPU_QSPI_FLASH_CMD_PAGE_PROGRAM 0x02U

#define PANPU_RCC_QSPISEL_POS           4U
#define PANPU_RCC_QSPISEL_MASK          (0x3UL << PANPU_RCC_QSPISEL_POS)
#define PANPU_RCC_AHB3_QSPI_EN          (0x1UL << 14U)
#define PANPU_RCC_AHB3_QSPI_RST         (0x1UL << 14U)

static CDNS_QSPI_TypeDef *const g_panpu_qspi_dev = (CDNS_QSPI_TypeDef *)QSPI_R_BASE;
static panpu_qspi_diag_t g_panpu_qspi_diag;
static bool g_panpu_qspi_ready = false;

static void panpu_qspi_stage(uint32_t step) { g_panpu_qspi_diag.step = step; }

static void panpu_qspi_stig_command_reset(CDNS_QSPI_STIG_CommandTypeDef *command) {
  memset(command, 0, sizeof(*command));
}

static int panpu_qspi_wait_idle(void) {
  uint32_t timeout = PANPU_QSPI_TIMEOUT_LOOPS;

  while (CDNS_QSPI_is_idle(g_panpu_qspi_dev) == 0U) {
    if (timeout == 0U) {
      return PANPU_QSPI_ERR_INIT_TIMEOUT;
    }
    timeout--;
  }

  return PANPU_QSPI_OK;
}

static int panpu_qspi_wait_stig_done(void) {
  uint32_t timeout = PANPU_QSPI_TIMEOUT_LOOPS;

  while ((g_panpu_qspi_dev->FLASH_CMD_CTRL &
          (0x01UL << CDNS_QSPI_STIG_EXECUTE_POS)) != 0U) {
    if (timeout == 0U) {
      return PANPU_QSPI_ERR_STIG_TIMEOUT;
    }
    timeout--;
  }

  timeout = PANPU_QSPI_TIMEOUT_LOOPS;
  while (CDNS_QSPI_STIGBusy(g_panpu_qspi_dev) != 0U) {
    if (timeout == 0U) {
      return PANPU_QSPI_ERR_STIG_TIMEOUT;
    }
    timeout--;
  }

  return PANPU_QSPI_OK;
}

static int panpu_qspi_stig_read(CDNS_QSPI_STIG_CommandTypeDef *command,
                                uint8_t *read_buffer, uint32_t num_bytes) {
  CDNS_QSPI_STIG_CommandTypeDef local_command = *command;
  int rc;

  if (num_bytes > 8U) {
    num_bytes = 8U;
  }

  local_command.ReadDataEnable = (num_bytes != 0U) ? 1U : 0U;
  local_command.ReadDataBytes = (uint8_t)num_bytes;

  CDNS_QSPI_STIGCommandSet(g_panpu_qspi_dev, &local_command);
  CDNS_QSPI_STIGExecute(g_panpu_qspi_dev);
  rc = panpu_qspi_wait_stig_done();
  if (rc != PANPU_QSPI_OK) {
    return rc;
  }

  if (num_bytes != 0U) {
    CDNS_QSPI_STIGReadDataGet(g_panpu_qspi_dev, read_buffer, num_bytes);
  }

  return PANPU_QSPI_OK;
}

static int panpu_qspi_flash_read_id(uint8_t *jedec_id) {
  CDNS_QSPI_STIG_CommandTypeDef command;
  int rc;

  panpu_qspi_stig_command_reset(&command);
  command.CommandCode = PANPU_QSPI_FLASH_CMD_READ_ID;
  command.ReadDataEnable = 1U;
  command.ReadDataBytes = 3U;

  rc = panpu_qspi_stig_read(&command, jedec_id, 3U);
  if (rc != PANPU_QSPI_OK) {
    return PANPU_QSPI_ERR_READ_ID;
  }

  return PANPU_QSPI_OK;
}

static int panpu_qspi_flash_read_status(uint8_t *status) {
  CDNS_QSPI_STIG_CommandTypeDef command;
  int rc;

  panpu_qspi_stig_command_reset(&command);
  command.CommandCode = PANPU_QSPI_FLASH_CMD_READ_STATUS;
  command.ReadDataEnable = 1U;
  command.ReadDataBytes = 1U;

  rc = panpu_qspi_stig_read(&command, status, 1U);
  if (rc != PANPU_QSPI_OK) {
    return PANPU_QSPI_ERR_READ_STATUS;
  }

  return PANPU_QSPI_OK;
}

static int panpu_qspi_flash_read(uint32_t address, uint8_t *read_buffer,
                                 uint32_t num_bytes) {
  CDNS_QSPI_STIG_CommandTypeDef command;
  int rc;

  if (num_bytes > 8U) {
    num_bytes = 8U;
  }

  panpu_qspi_stig_command_reset(&command);
  command.CommandCode = PANPU_QSPI_FLASH_CMD_READ_DATA;
  command.ReadDataEnable = 1U;
  command.ReadDataBytes = (uint8_t)num_bytes;
  command.AddressEnable = 1U;
  command.AddressBytes = 3U;
  command.Address = address;

  rc = panpu_qspi_stig_read(&command, read_buffer, num_bytes);
  if (rc != PANPU_QSPI_OK) {
    return PANPU_QSPI_ERR_READ_SAMPLE;
  }

  return PANPU_QSPI_OK;
}

static bool panpu_qspi_jedec_id_valid(const uint8_t *jedec_id) {
  return !((jedec_id[0] == 0x00U && jedec_id[1] == 0x00U &&
            jedec_id[2] == 0x00U) ||
           (jedec_id[0] == 0xFFU && jedec_id[1] == 0xFFU &&
            jedec_id[2] == 0xFFU));
}

static void panpu_qspi_clock_init(void) {
  RCC->D1CCIPR &= ~PANPU_RCC_QSPISEL_MASK;
  RCC->AHB3ENR |= PANPU_RCC_AHB3_QSPI_EN;
  (void)RCC->AHB3ENR;
  RCC->AHB3RSTR |= PANPU_RCC_AHB3_QSPI_RST;
  __DSB();
  RCC->AHB3RSTR &= ~PANPU_RCC_AHB3_QSPI_RST;
  __DSB();
  __ISB();
}

static int panpu_qspi_controller_init(void) {
  CDNS_QSPI_ReadInstructionTypeDef read_instruction;
  CDNS_QSPI_WriteInstructionTypeDef write_instruction;
  CDNS_QSPI_DeviceSizeTypeDef device_size;

  panpu_qspi_stage(0x11U);
  panpu_qspi_clock_init();

  panpu_qspi_stage(0x12U);
  g_panpu_qspi_diag.module_id = CDNS_QSPI_ModuleIDGet(g_panpu_qspi_dev);
  g_panpu_qspi_diag.config = g_panpu_qspi_dev->CONFIG;

  CDNS_QSPI_initial(g_panpu_qspi_dev);

  read_instruction.ReadOpcode = PANPU_QSPI_FLASH_CMD_READ_DATA;
  read_instruction.InstructionType = CDNS_QSPI_INSTR_STD;
  read_instruction.AddressType = CDNS_QSPI_TRANSFER_STD;
  read_instruction.DataType = CDNS_QSPI_TRANSFER_STD;
  read_instruction.ModeBitEnable = 0U;
  read_instruction.DummyClocks = 0U;
  read_instruction.DDREnable = 0U;
  CDNS_QSPI_ReadInstructionSet(g_panpu_qspi_dev, &read_instruction);

  write_instruction.WriteOpcode = PANPU_QSPI_FLASH_CMD_PAGE_PROGRAM;
  write_instruction.AddressType = CDNS_QSPI_TRANSFER_STD;
  write_instruction.DataType = CDNS_QSPI_TRANSFER_STD;
  write_instruction.DummyClocks = 0U;
  write_instruction.WELDisable = 0U;
  CDNS_QSPI_WriteInstructionSet(g_panpu_qspi_dev, &write_instruction);

  device_size.NumberAddrBytes = 3U;
  device_size.PageSize = 256U;
  device_size.BlockSize = 0U;
  device_size.ChipSelect0Size = 0U;
  device_size.ChipSelect1Size = 0U;
  device_size.ChipSelect2Size = 0U;
  device_size.ChipSelect3Size = 0U;
  CDNS_QSPI_DeviceSizeSet(g_panpu_qspi_dev, &device_size);

  CDNS_QSPI_ReadCaptureSet(g_panpu_qspi_dev, 1U, 0U, 0U, 0U);
  CDNS_QSPI_TXThresholdSet(g_panpu_qspi_dev, 1U);
  CDNS_QSPI_RXThresholdSet(g_panpu_qspi_dev, 1U);

  g_panpu_qspi_diag.config = g_panpu_qspi_dev->CONFIG;
  panpu_qspi_stage(0x13U);
  return panpu_qspi_wait_idle();
}

void panpu_qspi_board_init(void) { (void)panpu_qspi_init(); }

int panpu_qspi_init(void) {
  int rc;

  if (g_panpu_qspi_ready) {
    return PANPU_QSPI_OK;
  }

  memset(&g_panpu_qspi_diag, 0, sizeof(g_panpu_qspi_diag));
  panpu_qspi_stage(0x10U);

  rc = panpu_qspi_controller_init();
  g_panpu_qspi_diag.init_rc = (uint32_t)rc;
  g_panpu_qspi_ready = (rc == PANPU_QSPI_OK);
  return rc;
}

int panpu_qspi_probe(void) {
  int rc;

  panpu_qspi_stage(0x20U);
  rc = panpu_qspi_init();
  if (rc != PANPU_QSPI_OK) {
    g_panpu_qspi_diag.probe_rc = (uint32_t)rc;
    return rc;
  }

  panpu_qspi_stage(0x21U);
  rc = panpu_qspi_flash_read_id(g_panpu_qspi_diag.jedec_id);
  if (rc != PANPU_QSPI_OK) {
    g_panpu_qspi_diag.probe_rc = (uint32_t)rc;
    return rc;
  }

  if (!panpu_qspi_jedec_id_valid(g_panpu_qspi_diag.jedec_id)) {
    g_panpu_qspi_diag.probe_rc = PANPU_QSPI_ERR_INVALID_ID;
    return PANPU_QSPI_ERR_INVALID_ID;
  }

  panpu_qspi_stage(0x22U);
  rc = panpu_qspi_flash_read_status(&g_panpu_qspi_diag.flash_status);
  if (rc != PANPU_QSPI_OK) {
    g_panpu_qspi_diag.probe_rc = (uint32_t)rc;
    return rc;
  }

  panpu_qspi_stage(0x23U);
  rc = panpu_qspi_flash_read(PANPU_QSPI_READ_SAMPLE_ADDR,
                             g_panpu_qspi_diag.sample_data,
                             PANPU_QSPI_READ_SAMPLE_BYTES);
  g_panpu_qspi_diag.probe_rc = (uint32_t)rc;
  return rc;
}

bool panpu_qspi_is_ready(void) { return g_panpu_qspi_ready; }

const panpu_qspi_diag_t *panpu_qspi_diag_get(void) { return &g_panpu_qspi_diag; }
