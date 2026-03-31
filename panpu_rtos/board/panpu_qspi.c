#include "panpu_qspi.h"

#include "../../include/cdns_qspi.h"
#include "../../include/sys.h"

#include <stddef.h>

#define PANPU_QSPI_TIMEOUT_LOOPS       1000000UL
#define PANPU_QSPI_READ_SAMPLE_BYTES   8U
#define PANPU_QSPI_READ_SAMPLE_ADDR    0x00010000UL

#define PANPU_QSPI_FLASH_CMD_READ_ID      0x9FU
#define PANPU_QSPI_FLASH_CMD_READ_STATUS  0x05U
#define PANPU_QSPI_FLASH_CMD_READ_DATA    0x03U
#define PANPU_QSPI_FLASH_CMD_PAGE_PROGRAM 0x02U

#define PANPU_QSPI_UART_DUMMY_BAUD_DIV    0x03U
#define PANPU_QSPI_UART_DUMMY_MODE_BITS   0xA0U

#define PANPU_RCC_QSPISEL_POS           4U
#define PANPU_RCC_QSPISEL_MASK          (0x3UL << PANPU_RCC_QSPISEL_POS)
#define PANPU_RCC_AHB3_QSPI_EN          (0x1UL << 14U)
#define PANPU_RCC_AHB3_QSPI_RST         (0x1UL << 14U)

#ifndef PANPU_QSPI_ENABLE_CLOCK_INIT
#define PANPU_QSPI_ENABLE_CLOCK_INIT    1U
#endif

#ifndef PANPU_QSPI_CONTROLLER_BASE
#define PANPU_QSPI_CONTROLLER_BASE      QSPI_R_BASE
#endif

#ifndef PANPU_QSPI_CAPTURE_MODULE_ID
#define PANPU_QSPI_CAPTURE_MODULE_ID    1U
#endif

#ifndef PANPU_QSPI_XIP_BASE_ADDR
#define PANPU_QSPI_XIP_BASE_ADDR        0x10000000UL
#endif

static CDNS_QSPI_TypeDef *const g_panpu_qspi_dev =
    (CDNS_QSPI_TypeDef *)PANPU_QSPI_CONTROLLER_BASE;
static panpu_qspi_diag_t g_panpu_qspi_diag;
static bool g_panpu_qspi_ready = false;
static volatile uint32_t g_panpu_qspi_trace = 0U;

static void panpu_qspi_stage(uint32_t step) { g_panpu_qspi_diag.step = step; }

static void panpu_qspi_trace_set(uint32_t trace) { g_panpu_qspi_trace = trace; }

static void panpu_qspi_zero_bytes(void *buffer, size_t size) {
  uint8_t *bytes = (uint8_t *)buffer;

  while (size != 0U) {
    *bytes++ = 0U;
    size--;
  }
}

static void panpu_qspi_stig_command_reset(CDNS_QSPI_STIG_CommandTypeDef *command) {
  panpu_qspi_zero_bytes(command, sizeof(*command));
}

static void panpu_qspi_diag_reset(void) {
  panpu_qspi_zero_bytes(&g_panpu_qspi_diag, sizeof(g_panpu_qspi_diag));
}

static void panpu_qspi_apply_uart_dummy_config(void) {
  uint32_t config = g_panpu_qspi_dev->CONFIG;
  uint32_t mode = g_panpu_qspi_dev->MODE_BIT;

  config &= ~(0x0FUL << CDNS_QSPI_CONFIG_BAUD_DIV_POS);
  config |=
      ((uint32_t)PANPU_QSPI_UART_DUMMY_BAUD_DIV << CDNS_QSPI_CONFIG_BAUD_DIV_POS);
  config |= (0x01UL << CDNS_QSPI_CONFIG_DAC_EN_POS);
  config |= (0x01UL << CDNS_QSPI_CONFIG_EN_POS);
  g_panpu_qspi_dev->CONFIG = config;

  mode &= 0xFFFFFF00UL;
  mode |= PANPU_QSPI_UART_DUMMY_MODE_BITS;
  g_panpu_qspi_dev->MODE_BIT = mode;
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
#if (PANPU_QSPI_ENABLE_CLOCK_INIT == 0U)
  return;
#else
  RCC->D1CCIPR &= ~PANPU_RCC_QSPISEL_MASK;
  RCC->AHB3ENR |= PANPU_RCC_AHB3_QSPI_EN;
  (void)RCC->AHB3ENR;
  RCC->AHB3RSTR |= PANPU_RCC_AHB3_QSPI_RST;
  __DSB();
  RCC->AHB3RSTR &= ~PANPU_RCC_AHB3_QSPI_RST;
  __DSB();
  __ISB();
#endif
}

static int panpu_qspi_controller_init(void) {
  CDNS_QSPI_ReadInstructionTypeDef read_instruction;
  CDNS_QSPI_WriteInstructionTypeDef write_instruction;
  CDNS_QSPI_DeviceSizeTypeDef device_size;

  panpu_qspi_trace_set(0x40U);
  panpu_qspi_stage(0x11U);
  panpu_qspi_trace_set(0x41U);
  panpu_qspi_clock_init();
  panpu_qspi_trace_set(0x42U);

  panpu_qspi_stage(0x12U);
  panpu_qspi_trace_set(0x43U);
  g_panpu_qspi_diag.config = g_panpu_qspi_dev->CONFIG;
  panpu_qspi_trace_set(0x44U);
#if (PANPU_QSPI_CAPTURE_MODULE_ID != 0U)
  panpu_qspi_trace_set(0x45U);
  g_panpu_qspi_diag.module_id = CDNS_QSPI_ModuleIDGet(g_panpu_qspi_dev);
  panpu_qspi_trace_set(0x46U);
#else
  g_panpu_qspi_diag.module_id = 0U;
#endif

  panpu_qspi_trace_set(0x47U);
  CDNS_QSPI_initial(g_panpu_qspi_dev);
  panpu_qspi_trace_set(0x48U);

  panpu_qspi_trace_set(0x48A0U);
  panpu_qspi_apply_uart_dummy_config();
  panpu_qspi_trace_set(0x48A1U);

  panpu_qspi_trace_set(0x49U);
  read_instruction.ReadOpcode = PANPU_QSPI_FLASH_CMD_READ_DATA;
  read_instruction.InstructionType = CDNS_QSPI_INSTR_STD;
  read_instruction.AddressType = CDNS_QSPI_TRANSFER_STD;
  read_instruction.DataType = CDNS_QSPI_TRANSFER_STD;
  read_instruction.ModeBitEnable = 0U;
  read_instruction.DummyClocks = 0U;
  read_instruction.DDREnable = 0U;
  CDNS_QSPI_ReadInstructionSet(g_panpu_qspi_dev, &read_instruction);
  panpu_qspi_trace_set(0x4AU);

  panpu_qspi_trace_set(0x4BU);
  write_instruction.WriteOpcode = PANPU_QSPI_FLASH_CMD_PAGE_PROGRAM;
  write_instruction.AddressType = CDNS_QSPI_TRANSFER_STD;
  write_instruction.DataType = CDNS_QSPI_TRANSFER_STD;
  write_instruction.DummyClocks = 0U;
  write_instruction.WELDisable = 0U;
  CDNS_QSPI_WriteInstructionSet(g_panpu_qspi_dev, &write_instruction);
  panpu_qspi_trace_set(0x4CU);

  panpu_qspi_trace_set(0x4DU);
  device_size.NumberAddrBytes = 3U;
  device_size.PageSize = 256U;
  device_size.BlockSize = 0U;
  device_size.ChipSelect0Size = 0U;
  device_size.ChipSelect1Size = 0U;
  device_size.ChipSelect2Size = 0U;
  device_size.ChipSelect3Size = 0U;
  CDNS_QSPI_DeviceSizeSet(g_panpu_qspi_dev, &device_size);
  panpu_qspi_trace_set(0x4EU);

  panpu_qspi_trace_set(0x4FU);
  CDNS_QSPI_ReadCaptureSet(g_panpu_qspi_dev, 1U, 0U, 0U, 0U);
  panpu_qspi_trace_set(0x50U);
  CDNS_QSPI_TXThresholdSet(g_panpu_qspi_dev, 1U);
  panpu_qspi_trace_set(0x51U);
  CDNS_QSPI_RXThresholdSet(g_panpu_qspi_dev, 1U);
  panpu_qspi_trace_set(0x52U);

  panpu_qspi_trace_set(0x53U);
  g_panpu_qspi_diag.config = g_panpu_qspi_dev->CONFIG;
  panpu_qspi_trace_set(0x54U);
  panpu_qspi_stage(0x13U);
  panpu_qspi_trace_set(0x55U);
  return panpu_qspi_wait_idle();
}

void panpu_qspi_board_init(void) { (void)panpu_qspi_init(); }

int panpu_qspi_init(void) {
  int rc;

  panpu_qspi_trace_set(0x30U);
  if (g_panpu_qspi_ready) {
    panpu_qspi_trace_set(0x31U);
    return PANPU_QSPI_OK;
  }

  panpu_qspi_trace_set(0x32U);
  panpu_qspi_diag_reset();
  panpu_qspi_trace_set(0x33U);
  panpu_qspi_stage(0x10U);

  panpu_qspi_trace_set(0x34U);
  rc = panpu_qspi_controller_init();
  g_panpu_qspi_diag.init_rc = (uint32_t)rc;
  g_panpu_qspi_ready = (rc == PANPU_QSPI_OK);
  panpu_qspi_trace_set(0x35U);
  return rc;
}

int panpu_qspi_probe(void) {
  int rc;

  panpu_qspi_trace_set(0x20U);
  panpu_qspi_stage(0x20U);
  panpu_qspi_trace_set(0x21U);
  rc = panpu_qspi_init();
  if (rc != PANPU_QSPI_OK) {
    g_panpu_qspi_diag.probe_rc = (uint32_t)rc;
    panpu_qspi_trace_set(0x22U);
    return rc;
  }

  panpu_qspi_trace_set(0x23U);
  panpu_qspi_stage(0x21U);
  rc = panpu_qspi_flash_read_id(g_panpu_qspi_diag.jedec_id);
  if (rc != PANPU_QSPI_OK) {
    g_panpu_qspi_diag.probe_rc = (uint32_t)rc;
    panpu_qspi_trace_set(0x24U);
    return rc;
  }

  if (!panpu_qspi_jedec_id_valid(g_panpu_qspi_diag.jedec_id)) {
    g_panpu_qspi_diag.probe_rc = PANPU_QSPI_ERR_INVALID_ID;
    panpu_qspi_trace_set(0x25U);
    return PANPU_QSPI_ERR_INVALID_ID;
  }

  panpu_qspi_trace_set(0x26U);
  panpu_qspi_stage(0x22U);
  rc = panpu_qspi_flash_read_status(&g_panpu_qspi_diag.flash_status);
  if (rc != PANPU_QSPI_OK) {
    g_panpu_qspi_diag.probe_rc = (uint32_t)rc;
    panpu_qspi_trace_set(0x27U);
    return rc;
  }

  panpu_qspi_trace_set(0x28U);
  panpu_qspi_stage(0x23U);
  rc = panpu_qspi_flash_read(PANPU_QSPI_READ_SAMPLE_ADDR,
                             g_panpu_qspi_diag.sample_data,
                             PANPU_QSPI_READ_SAMPLE_BYTES);
  g_panpu_qspi_diag.probe_rc = (uint32_t)rc;
  panpu_qspi_trace_set(0x29U);
  return rc;
}

int panpu_qspi_flash_boot_validate(void) {
  panpu_qspi_trace_set(0x60U);
  panpu_qspi_diag_reset();
  panpu_qspi_stage(0x30U);

  if (SCB->VTOR != PANPU_QSPI_XIP_BASE_ADDR) {
    g_panpu_qspi_diag.probe_rc = PANPU_QSPI_ERR_FLASH_VTOR;
    panpu_qspi_trace_set(0x61U);
    return PANPU_QSPI_ERR_FLASH_VTOR;
  }

  panpu_qspi_trace_set(0x62U);
  g_panpu_qspi_diag.config = g_panpu_qspi_dev->CONFIG;
  g_panpu_qspi_diag.init_rc = PANPU_QSPI_OK;
  g_panpu_qspi_diag.probe_rc = PANPU_QSPI_OK;
  g_panpu_qspi_ready = true;
  panpu_qspi_stage(0x31U);
  panpu_qspi_trace_set(0x63U);
  return PANPU_QSPI_OK;
}

bool panpu_qspi_is_ready(void) { return g_panpu_qspi_ready; }

const panpu_qspi_diag_t *panpu_qspi_diag_get(void) { return &g_panpu_qspi_diag; }

uint32_t panpu_qspi_trace_get(void) { return g_panpu_qspi_trace; }
