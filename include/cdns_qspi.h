/*
 * CDNS QSPI driver
 *
 * Copyright (c) 2026 XXX Ltd.  All Rights Reserved.
 */

#ifndef CDNS_QSPI_H_
#define CDNS_QSPI_H_

#include <stdint.h>

#ifndef __I
#define __I  volatile const
#endif

#ifndef __O
#define __O  volatile
#endif

#ifndef __IO
#define __IO volatile
#endif

typedef struct
{
__IO uint32_t CONFIG;                     // +0x00
__IO uint32_t DEV_RD_INSTR;               // +0x04
__IO uint32_t DEV_WR_INSTR;               // +0x08
__IO uint32_t DEV_DELAY;                  // +0x0C
__IO uint32_t RD_DATA_CAPTURE;            // +0x10
__IO uint32_t DEV_SIZE;                   // +0x14
__IO uint32_t SRAM_PARTITION;             // +0x18
__IO uint32_t INDIRECT_AHB_TRIGGER_ADDR;  // +0x1C
__IO uint32_t DMA_PERIPHERAL_CONFIG;      // +0x20
__IO uint32_t REMAP_ADDR;                 // +0x24
__IO uint32_t MODE_BIT;                   // +0x28
__I  uint32_t SRAM_FILL_LEVEL;            // +0x2C
__IO uint32_t TX_THRESHOLD;               // +0x30
__IO uint32_t RX_THRESHOLD;               // +0x34
__IO uint32_t WR_COMPLETION_CTRL;         // +0x38
__IO uint32_t POLLING_EXPIRATION;         // +0x3C
__IO uint32_t INTERRUPT_STATUS;           // +0x40
__IO uint32_t INTERRUPT_MASK;             // +0x44
     uint32_t RESERVED0[2];               // +0x48 ~ +0x4C
__IO uint32_t LOWER_WR_PROTECT;           // +0x50
__IO uint32_t UPPER_WR_PROTECT;           // +0x54
__IO uint32_t WR_PROTECT;                 // +0x58
     uint32_t RESERVED1;                  // +0x5C
__IO uint32_t INDIRECT_RD_CTRL;           // +0x60
__IO uint32_t INDIRECT_RD_WATERMARK;      // +0x64
__IO uint32_t INDIRECT_RD_START_ADDR;     // +0x68
__IO uint32_t INDIRECT_RD_NUM_BYTES;      // +0x6C
__IO uint32_t INDIRECT_WR_CTRL;           // +0x70
__IO uint32_t INDIRECT_WR_WATERMARK;      // +0x74
__IO uint32_t INDIRECT_WR_START_ADDR;     // +0x78
__IO uint32_t INDIRECT_WR_NUM_BYTES;      // +0x7C
__IO uint32_t INDIRECT_RANGE;             // +0x80
     uint32_t RESERVED2[2];               // +0x84 ~ +0x88
__IO uint32_t FLASH_CMD_CTRL_MEM;         // +0x8C
__IO uint32_t FLASH_CMD_CTRL;             // +0x90
__IO uint32_t FLASH_CMD_ADDR;             // +0x94
     uint32_t RESERVED3[2];               // +0x98 ~ +0x9C
__I  uint32_t FLASH_CMD_RD_DATA_LOWER;    // +0xA0
__I  uint32_t FLASH_CMD_RD_DATA_UPPER;    // +0xA4
__IO uint32_t FLASH_CMD_WR_DATA_LOWER;    // +0xA8
__IO uint32_t FLASH_CMD_WR_DATA_UPPER;    // +0xAC
__I  uint32_t POLLING_FLASH_STATUS;       // +0xB0
     uint32_t RESERVED4[18];              // +0xB4 ~ +0xF8
__I  uint32_t MODULE_ID;                  // +0xFC
}CDNS_QSPI_TypeDef;

#define CDNS_QSPI_CONFIG_EN_POS                 0U
#define CDNS_QSPI_CONFIG_CPOL_POS               1U
#define CDNS_QSPI_CONFIG_CPHA_POS               2U
#define CDNS_QSPI_CONFIG_DAC_EN_POS             7U
#define CDNS_QSPI_CONFIG_LEGACY_IP_EN_POS       8U
#define CDNS_QSPI_CONFIG_DECODE_EN_POS          9U
#define CDNS_QSPI_CONFIG_CS_POS                 10U
#define CDNS_QSPI_CONFIG_WP_EN_POS              14U
#define CDNS_QSPI_CONFIG_DMA_EN_POS             15U
#define CDNS_QSPI_CONFIG_REMAP_EN_POS           16U
#define CDNS_QSPI_CONFIG_ENTER_XIP_NEXT_POS     17U
#define CDNS_QSPI_CONFIG_ENTER_XIP_IMM_POS      18U
#define CDNS_QSPI_CONFIG_BAUD_DIV_POS           19U
#define CDNS_QSPI_CONFIG_AHB_DECODER_EN_POS     23U
#define CDNS_QSPI_CONFIG_DTR_EN_POS             24U
#define CDNS_QSPI_CONFIG_IDLE_POS               31U

#define CDNS_QSPI_DEV_RD_INSTR_OPCODE_POS       0U
#define CDNS_QSPI_DEV_RD_INSTR_TYPE_POS         8U
#define CDNS_QSPI_DEV_RD_DDR_EN_POS             10U
#define CDNS_QSPI_DEV_RD_ADDR_TYPE_POS          12U
#define CDNS_QSPI_DEV_RD_DATA_TYPE_POS          16U
#define CDNS_QSPI_DEV_RD_MODE_EN_POS            20U
#define CDNS_QSPI_DEV_RD_DUMMY_POS              24U

#define CDNS_QSPI_DEV_WR_INSTR_OPCODE_POS       0U
#define CDNS_QSPI_DEV_WR_WEL_DIS_POS            8U
#define CDNS_QSPI_DEV_WR_ADDR_TYPE_POS          12U
#define CDNS_QSPI_DEV_WR_DATA_TYPE_POS          16U
#define CDNS_QSPI_DEV_WR_DUMMY_POS              24U

#define CDNS_QSPI_RD_CAPTURE_LOOPBACK_BYPASS_POS 0U
#define CDNS_QSPI_RD_CAPTURE_DELAY_POS          1U
#define CDNS_QSPI_RD_CAPTURE_SAMPLE_EDGE_POS    5U
#define CDNS_QSPI_RD_CAPTURE_TX_DDR_DELAY_POS   16U

#define CDNS_QSPI_INDIRECT_CTRL_START_POS       0U
#define CDNS_QSPI_INDIRECT_CTRL_CANCEL_POS      1U
#define CDNS_QSPI_INDIRECT_CTRL_BUSY_POS        2U
#define CDNS_QSPI_INDIRECT_CTRL_DONE_POS        5U
#define CDNS_QSPI_INDIRECT_CTRL_DONE_COUNT_POS  6U

#define CDNS_QSPI_STIG_MEM_REQ_POS              0U
#define CDNS_QSPI_STIG_MEM_REQ_BUSY_POS         1U
#define CDNS_QSPI_STIG_MEM_READ_DATA_POS        8U
#define CDNS_QSPI_STIG_MEM_READ_BYTES_POS       16U
#define CDNS_QSPI_STIG_MEM_BANK_ADDR_POS        20U

#define CDNS_QSPI_STIG_EXECUTE_POS              0U
#define CDNS_QSPI_STIG_BUSY_POS                 1U
#define CDNS_QSPI_STIG_MEM_EN_POS               2U
#define CDNS_QSPI_STIG_DUMMY_POS                7U
#define CDNS_QSPI_STIG_WR_BYTES_POS             12U
#define CDNS_QSPI_STIG_WR_EN_POS                15U
#define CDNS_QSPI_STIG_ADDR_BYTES_POS           16U
#define CDNS_QSPI_STIG_MODE_EN_POS              18U
#define CDNS_QSPI_STIG_ADDR_EN_POS              19U
#define CDNS_QSPI_STIG_RD_BYTES_POS             20U
#define CDNS_QSPI_STIG_RD_EN_POS                23U
#define CDNS_QSPI_STIG_OPCODE_POS               24U

#define CDNS_QSPI_DEFAULT_CONFIG_VALUE          0x00780081UL
#define CDNS_QSPI_DEFAULT_RD_INSTR_VALUE        0x00000003UL
#define CDNS_QSPI_DEFAULT_WR_INSTR_VALUE        0x00000002UL
#define CDNS_QSPI_DEFAULT_RD_CAPTURE_VALUE      0x00000001UL
#define CDNS_QSPI_DEFAULT_DEV_SIZE_VALUE        0x00001002UL
#define CDNS_QSPI_DEFAULT_TX_THRESHOLD_VALUE    0x00000001UL
#define CDNS_QSPI_DEFAULT_RX_THRESHOLD_VALUE    0x00000001UL
#define CDNS_QSPI_DEFAULT_WR_COMPLETION_VALUE   0x00010005UL
#define CDNS_QSPI_DEFAULT_POLLING_EXP_VALUE     0xFFFFFFFFUL

#define CDNS_QSPI_TRANSFER_STD                  0x00U
#define CDNS_QSPI_TRANSFER_DUAL                 0x01U
#define CDNS_QSPI_TRANSFER_QUAD                 0x02U

#define CDNS_QSPI_INSTR_STD                     0x00U
#define CDNS_QSPI_INSTR_DUAL                    0x01U
#define CDNS_QSPI_INSTR_QUAD                    0x02U

#define CDNS_QSPI_STIG_MEM_READ_16BYTE          0x00U
#define CDNS_QSPI_STIG_MEM_READ_32BYTE          0x01U
#define CDNS_QSPI_STIG_MEM_READ_64BYTE          0x02U
#define CDNS_QSPI_STIG_MEM_READ_128BYTE         0x03U
#define CDNS_QSPI_STIG_MEM_READ_256BYTE         0x04U
#define CDNS_QSPI_STIG_MEM_READ_512BYTE         0x05U

typedef struct
{
	uint8_t Enable;
	uint8_t ClockPolarity;
	uint8_t ClockPhase;
	uint8_t DirectAccessEnable;
	uint8_t LegacyIPEnable;
	uint8_t DecodeEnable;
	uint8_t ChipSelect;
	uint8_t WriteProtectEnable;
	uint8_t DMAEnable;
	uint8_t RemapEnable;
	uint8_t EnterXIPOnNextRead;
	uint8_t EnterXIPImmediate;
	uint8_t BaudRateDiv;
	uint8_t AHBDecoderEnable;
	uint8_t DTREnable;
}CDNS_QSPI_ConfigTypeDef;

typedef struct
{
	uint8_t ReadOpcode;
	uint8_t InstructionType;
	uint8_t AddressType;
	uint8_t DataType;
	uint8_t ModeBitEnable;
	uint8_t DummyClocks;
	uint8_t DDREnable;
}CDNS_QSPI_ReadInstructionTypeDef;

typedef struct
{
	uint8_t WriteOpcode;
	uint8_t AddressType;
	uint8_t DataType;
	uint8_t DummyClocks;
	uint8_t WELDisable;
}CDNS_QSPI_WriteInstructionTypeDef;

typedef struct
{
	uint8_t NumberAddrBytes;
	uint16_t PageSize;
	uint8_t BlockSize;
	uint8_t ChipSelect0Size;
	uint8_t ChipSelect1Size;
	uint8_t ChipSelect2Size;
	uint8_t ChipSelect3Size;
}CDNS_QSPI_DeviceSizeTypeDef;

typedef struct
{
	uint8_t CommandCode;
	uint8_t ReadDataEnable;
	uint8_t ReadDataBytes;
	uint8_t AddressEnable;
	uint8_t ModeBitEnable;
	uint8_t AddressBytes;
	uint8_t WriteDataEnable;
	uint8_t WriteDataBytes;
	uint8_t DummyCycles;
	uint8_t MemoryBankEnable;
	uint32_t Address;
}CDNS_QSPI_STIG_CommandTypeDef;

extern void CDNS_QSPI_disable(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV);
extern void CDNS_QSPI_enable(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV);
extern uint32_t CDNS_QSPI_is_idle(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV);
extern void CDNS_QSPI_wait_idle(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV);
extern void CDNS_QSPI_initial(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV);

extern void CDNS_QSPI_ConfigSet(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV, CDNS_QSPI_ConfigTypeDef *Config);
extern void CDNS_QSPI_ReadInstructionSet(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV, CDNS_QSPI_ReadInstructionTypeDef *ReadInstruction);
extern void CDNS_QSPI_WriteInstructionSet(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV, CDNS_QSPI_WriteInstructionTypeDef *WriteInstruction);
extern void CDNS_QSPI_DeviceDelaySet(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV, uint8_t CSSOT, uint8_t CSEOT, uint8_t CSDADS, uint8_t CSDA);
extern void CDNS_QSPI_ReadCaptureSet(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV, uint8_t BypassLoopback, uint8_t Delay, uint8_t SampleEdge, uint8_t TxDDRDelay);
extern void CDNS_QSPI_DeviceSizeSet(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV, CDNS_QSPI_DeviceSizeTypeDef *DeviceSize);
extern void CDNS_QSPI_SRAMPartitionSet(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV, uint32_t SRAMPartition);
extern void CDNS_QSPI_IndirectAHBTriggerSet(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV, uint32_t TriggerAddress);
extern void CDNS_QSPI_DMAConfigSet(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV, uint8_t SingleRequestSize, uint8_t BurstRequestSize);
extern void CDNS_QSPI_RemapSet(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV, uint32_t RemapAddress);
extern void CDNS_QSPI_ModeBitsSet(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV, uint8_t ModeBits);
extern void CDNS_QSPI_TXThresholdSet(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV, uint16_t Threshold);
extern void CDNS_QSPI_RXThresholdSet(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV, uint16_t Threshold);
extern void CDNS_QSPI_WriteCompletionSet(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV, uint32_t WriteCompletion);
extern void CDNS_QSPI_PollingExpirationSet(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV, uint32_t PollingExpiration);

extern uint32_t CDNS_QSPI_InterruptStatusGet(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV);
extern void CDNS_QSPI_InterruptStatusClear(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV, uint32_t InterruptStatus);
extern uint32_t CDNS_QSPI_InterruptMaskGet(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV);
extern void CDNS_QSPI_InterruptMaskSet(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV, uint32_t InterruptMask);
extern uint16_t CDNS_QSPI_IndirectReadFillLevelGet(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV);
extern uint16_t CDNS_QSPI_IndirectWriteFillLevelGet(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV);

extern void CDNS_QSPI_LowerWriteProtectSet(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV, uint32_t LowerWriteProtect);
extern void CDNS_QSPI_UpperWriteProtectSet(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV, uint32_t UpperWriteProtect);
extern void CDNS_QSPI_WriteProtectSet(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV, uint32_t WriteProtect);

extern void CDNS_QSPI_IndirectReadSetup(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV, uint32_t StartAddress, uint32_t NumberBytes, uint16_t Watermark);
extern void CDNS_QSPI_IndirectReadStart(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV);
extern void CDNS_QSPI_IndirectReadCancel(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV);
extern uint32_t CDNS_QSPI_IndirectReadBusy(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV);
extern uint32_t CDNS_QSPI_IndirectReadDone(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV);
extern void CDNS_QSPI_IndirectReadDoneClear(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV);
extern uint32_t CDNS_QSPI_IndirectReadDoneCount(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV);

extern void CDNS_QSPI_IndirectWriteSetup(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV, uint32_t StartAddress, uint32_t NumberBytes, uint16_t Watermark);
extern void CDNS_QSPI_IndirectWriteStart(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV);
extern void CDNS_QSPI_IndirectWriteCancel(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV);
extern uint32_t CDNS_QSPI_IndirectWriteBusy(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV);
extern uint32_t CDNS_QSPI_IndirectWriteDone(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV);
extern void CDNS_QSPI_IndirectWriteDoneClear(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV);
extern uint32_t CDNS_QSPI_IndirectWriteDoneCount(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV);

extern void CDNS_QSPI_IndirectRangeSet(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV, uint8_t IndirectRangeWidth);
extern void CDNS_QSPI_STIGMemoryConfig(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV, uint8_t ReadDataByte, uint8_t ReadDataBytes, uint16_t MemoryBankAddress);
extern void CDNS_QSPI_STIGMemoryRequest(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV);
extern uint32_t CDNS_QSPI_STIGMemoryBusy(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV);
extern void CDNS_QSPI_STIGMemoryWaitDone(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV);
extern uint8_t CDNS_QSPI_STIGMemoryReadByte(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV);

extern void CDNS_QSPI_STIGCommandSet(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV, CDNS_QSPI_STIG_CommandTypeDef *STIGCommand);
extern void CDNS_QSPI_STIGExecute(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV);
extern uint32_t CDNS_QSPI_STIGBusy(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV);
extern void CDNS_QSPI_STIGWaitDone(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV);
extern void CDNS_QSPI_STIGWriteDataSet(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV, uint8_t *WriteBuffer, uint32_t numByte);
extern void CDNS_QSPI_STIGReadDataGet(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV, uint8_t *ReadBuffer, uint32_t numByte);
extern void CDNS_QSPI_STIGWrite(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV, CDNS_QSPI_STIG_CommandTypeDef *STIGCommand, uint8_t *WriteBuffer, uint32_t numByte);
extern void CDNS_QSPI_STIGRead(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV, CDNS_QSPI_STIG_CommandTypeDef *STIGCommand, uint8_t *ReadBuffer, uint32_t numByte);

extern uint32_t CDNS_QSPI_PollingFlashStatusGet(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV);
extern uint32_t CDNS_QSPI_ModuleIDGet(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV);

#endif
