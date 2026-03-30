/*
 * CDNS QSPI driver
 *
 * Copyright (c) 2026 XXX Ltd.  All Rights Reserved.
 */

#include "cdns_qspi.h"

static uint32_t CDNS_QSPI_build_config(CDNS_QSPI_ConfigTypeDef *Config)
{
	uint32_t configValue = 0;

	configValue |= ((uint32_t)(Config->Enable & 0x01U) << CDNS_QSPI_CONFIG_EN_POS);
	configValue |= ((uint32_t)(Config->ClockPolarity & 0x01U) << CDNS_QSPI_CONFIG_CPOL_POS);
	configValue |= ((uint32_t)(Config->ClockPhase & 0x01U) << CDNS_QSPI_CONFIG_CPHA_POS);
	configValue |= ((uint32_t)(Config->DirectAccessEnable & 0x01U) << CDNS_QSPI_CONFIG_DAC_EN_POS);
	configValue |= ((uint32_t)(Config->LegacyIPEnable & 0x01U) << CDNS_QSPI_CONFIG_LEGACY_IP_EN_POS);
	configValue |= ((uint32_t)(Config->DecodeEnable & 0x01U) << CDNS_QSPI_CONFIG_DECODE_EN_POS);
	configValue |= ((uint32_t)(Config->ChipSelect & 0x0FU) << CDNS_QSPI_CONFIG_CS_POS);
	configValue |= ((uint32_t)(Config->WriteProtectEnable & 0x01U) << CDNS_QSPI_CONFIG_WP_EN_POS);
	configValue |= ((uint32_t)(Config->DMAEnable & 0x01U) << CDNS_QSPI_CONFIG_DMA_EN_POS);
	configValue |= ((uint32_t)(Config->RemapEnable & 0x01U) << CDNS_QSPI_CONFIG_REMAP_EN_POS);
	configValue |= ((uint32_t)(Config->EnterXIPOnNextRead & 0x01U) << CDNS_QSPI_CONFIG_ENTER_XIP_NEXT_POS);
	configValue |= ((uint32_t)(Config->EnterXIPImmediate & 0x01U) << CDNS_QSPI_CONFIG_ENTER_XIP_IMM_POS);
	configValue |= ((uint32_t)(Config->BaudRateDiv & 0x0FU) << CDNS_QSPI_CONFIG_BAUD_DIV_POS);
	configValue |= ((uint32_t)(Config->AHBDecoderEnable & 0x01U) << CDNS_QSPI_CONFIG_AHB_DECODER_EN_POS);
	configValue |= ((uint32_t)(Config->DTREnable & 0x01U) << CDNS_QSPI_CONFIG_DTR_EN_POS);

	return configValue;
}

static uint32_t CDNS_QSPI_build_read_instruction(CDNS_QSPI_ReadInstructionTypeDef *ReadInstruction)
{
	uint32_t readInstructionValue = 0;

	readInstructionValue |= ((uint32_t)ReadInstruction->ReadOpcode << CDNS_QSPI_DEV_RD_INSTR_OPCODE_POS);
	readInstructionValue |= ((uint32_t)(ReadInstruction->InstructionType & 0x03U) << CDNS_QSPI_DEV_RD_INSTR_TYPE_POS);
	readInstructionValue |= ((uint32_t)(ReadInstruction->DDREnable & 0x01U) << CDNS_QSPI_DEV_RD_DDR_EN_POS);
	readInstructionValue |= ((uint32_t)(ReadInstruction->AddressType & 0x03U) << CDNS_QSPI_DEV_RD_ADDR_TYPE_POS);
	readInstructionValue |= ((uint32_t)(ReadInstruction->DataType & 0x03U) << CDNS_QSPI_DEV_RD_DATA_TYPE_POS);
	readInstructionValue |= ((uint32_t)(ReadInstruction->ModeBitEnable & 0x01U) << CDNS_QSPI_DEV_RD_MODE_EN_POS);
	readInstructionValue |= ((uint32_t)(ReadInstruction->DummyClocks & 0x1FU) << CDNS_QSPI_DEV_RD_DUMMY_POS);

	return readInstructionValue;
}

static uint32_t CDNS_QSPI_build_write_instruction(CDNS_QSPI_WriteInstructionTypeDef *WriteInstruction)
{
	uint32_t writeInstructionValue = 0;

	writeInstructionValue |= ((uint32_t)WriteInstruction->WriteOpcode << CDNS_QSPI_DEV_WR_INSTR_OPCODE_POS);
	writeInstructionValue |= ((uint32_t)(WriteInstruction->WELDisable & 0x01U) << CDNS_QSPI_DEV_WR_WEL_DIS_POS);
	writeInstructionValue |= ((uint32_t)(WriteInstruction->AddressType & 0x03U) << CDNS_QSPI_DEV_WR_ADDR_TYPE_POS);
	writeInstructionValue |= ((uint32_t)(WriteInstruction->DataType & 0x03U) << CDNS_QSPI_DEV_WR_DATA_TYPE_POS);
	writeInstructionValue |= ((uint32_t)(WriteInstruction->DummyClocks & 0x1FU) << CDNS_QSPI_DEV_WR_DUMMY_POS);

	return writeInstructionValue;
}

static uint32_t CDNS_QSPI_build_device_size(CDNS_QSPI_DeviceSizeTypeDef *DeviceSize)
{
	uint32_t deviceSizeValue = 0;
	uint8_t numberAddrBytes = 0;

	if(DeviceSize->NumberAddrBytes != 0U)
	{
		numberAddrBytes = DeviceSize->NumberAddrBytes - 1U;
	}

	deviceSizeValue |= ((uint32_t)(numberAddrBytes & 0x0FU) << 0);
	deviceSizeValue |= ((uint32_t)(DeviceSize->PageSize & 0x0FFFU) << 4);
	deviceSizeValue |= ((uint32_t)(DeviceSize->BlockSize & 0x1FU) << 16);
	deviceSizeValue |= ((uint32_t)(DeviceSize->ChipSelect0Size & 0x03U) << 21);
	deviceSizeValue |= ((uint32_t)(DeviceSize->ChipSelect1Size & 0x03U) << 23);
	deviceSizeValue |= ((uint32_t)(DeviceSize->ChipSelect2Size & 0x03U) << 25);
	deviceSizeValue |= ((uint32_t)(DeviceSize->ChipSelect3Size & 0x03U) << 27);

	return deviceSizeValue;
}

static uint32_t CDNS_QSPI_build_stig_command(CDNS_QSPI_STIG_CommandTypeDef *STIGCommand)
{
	uint32_t stigCommandValue = 0;

	stigCommandValue |= ((uint32_t)STIGCommand->CommandCode << CDNS_QSPI_STIG_OPCODE_POS);
	stigCommandValue |= ((uint32_t)(STIGCommand->ReadDataEnable & 0x01U) << CDNS_QSPI_STIG_RD_EN_POS);
	stigCommandValue |= ((uint32_t)(STIGCommand->AddressEnable & 0x01U) << CDNS_QSPI_STIG_ADDR_EN_POS);
	stigCommandValue |= ((uint32_t)(STIGCommand->ModeBitEnable & 0x01U) << CDNS_QSPI_STIG_MODE_EN_POS);
	stigCommandValue |= ((uint32_t)(STIGCommand->WriteDataEnable & 0x01U) << CDNS_QSPI_STIG_WR_EN_POS);
	stigCommandValue |= ((uint32_t)(STIGCommand->DummyCycles & 0x1FU) << CDNS_QSPI_STIG_DUMMY_POS);
	stigCommandValue |= ((uint32_t)(STIGCommand->MemoryBankEnable & 0x01U) << CDNS_QSPI_STIG_MEM_EN_POS);

	if((STIGCommand->ReadDataEnable != 0U) && (STIGCommand->ReadDataBytes != 0U))
	{
		stigCommandValue |= ((uint32_t)((STIGCommand->ReadDataBytes - 1U) & 0x07U) << CDNS_QSPI_STIG_RD_BYTES_POS);
	}

	if((STIGCommand->AddressEnable != 0U) && (STIGCommand->AddressBytes != 0U))
	{
		stigCommandValue |= ((uint32_t)((STIGCommand->AddressBytes - 1U) & 0x03U) << CDNS_QSPI_STIG_ADDR_BYTES_POS);
	}

	if((STIGCommand->WriteDataEnable != 0U) && (STIGCommand->WriteDataBytes != 0U))
	{
		stigCommandValue |= ((uint32_t)((STIGCommand->WriteDataBytes - 1U) & 0x07U) << CDNS_QSPI_STIG_WR_BYTES_POS);
	}

	return stigCommandValue;
}

static uint32_t CDNS_QSPI_pack_data_word(uint8_t *Buffer, uint32_t Offset, uint32_t numByte)
{
	uint32_t dataWord = 0;
	uint32_t byteCnt = 0;

	for(byteCnt = 0; byteCnt < 4U; byteCnt++)
	{
		if((Offset + byteCnt) < numByte)
		{
			dataWord |= ((uint32_t)Buffer[Offset + byteCnt] << (byteCnt * 8U));
		}
	}

	return dataWord;
}

static void CDNS_QSPI_unpack_data_word(uint32_t DataWord, uint8_t *Buffer, uint32_t Offset, uint32_t numByte)
{
	uint32_t byteCnt = 0;

	for(byteCnt = 0; byteCnt < 4U; byteCnt++)
	{
		if((Offset + byteCnt) < numByte)
		{
			Buffer[Offset + byteCnt] = (uint8_t)(DataWord >> (byteCnt * 8U));
		}
	}
}

void CDNS_QSPI_disable(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV)
{
  // Disable CDNS QSPI Device
	CDNS_QSPI_DEV->CONFIG &= ~(0x01UL << CDNS_QSPI_CONFIG_EN_POS);
}

void CDNS_QSPI_enable(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV)
{
  // Enable CDNS QSPI Device
	CDNS_QSPI_DEV->CONFIG |= (0x01UL << CDNS_QSPI_CONFIG_EN_POS);
}

uint32_t CDNS_QSPI_is_idle(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV)
{
	return ((CDNS_QSPI_DEV->CONFIG >> CDNS_QSPI_CONFIG_IDLE_POS) & 0x01UL);
}

void CDNS_QSPI_wait_idle(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV)
{
	// Check idle state, if busy, then wait
	while(CDNS_QSPI_is_idle(CDNS_QSPI_DEV) == 0U)
	{
	}
}

void CDNS_QSPI_initial(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV)
{
	/* ***** Initial CDNS_QSPI ***** */
	CDNS_QSPI_disable(CDNS_QSPI_DEV);

	CDNS_QSPI_DEV->DEV_RD_INSTR              = CDNS_QSPI_DEFAULT_RD_INSTR_VALUE;
	CDNS_QSPI_DEV->DEV_WR_INSTR              = CDNS_QSPI_DEFAULT_WR_INSTR_VALUE;
	CDNS_QSPI_DEV->DEV_DELAY                 = 0x00000000UL;
	CDNS_QSPI_DEV->RD_DATA_CAPTURE           = CDNS_QSPI_DEFAULT_RD_CAPTURE_VALUE;
	CDNS_QSPI_DEV->DEV_SIZE                  = CDNS_QSPI_DEFAULT_DEV_SIZE_VALUE;
	CDNS_QSPI_DEV->SRAM_PARTITION            = 0x00000000UL;
	CDNS_QSPI_DEV->INDIRECT_AHB_TRIGGER_ADDR = 0x00000000UL;
	CDNS_QSPI_DEV->DMA_PERIPHERAL_CONFIG     = 0x00000000UL;
	CDNS_QSPI_DEV->REMAP_ADDR                = 0x00000000UL;
	CDNS_QSPI_DEV->MODE_BIT                  = 0x00000000UL;
	CDNS_QSPI_DEV->TX_THRESHOLD              = CDNS_QSPI_DEFAULT_TX_THRESHOLD_VALUE;
	CDNS_QSPI_DEV->RX_THRESHOLD              = CDNS_QSPI_DEFAULT_RX_THRESHOLD_VALUE;
	CDNS_QSPI_DEV->WR_COMPLETION_CTRL        = CDNS_QSPI_DEFAULT_WR_COMPLETION_VALUE;
	CDNS_QSPI_DEV->POLLING_EXPIRATION        = CDNS_QSPI_DEFAULT_POLLING_EXP_VALUE;
	CDNS_QSPI_DEV->INTERRUPT_MASK            = 0x00000000UL;
	CDNS_QSPI_DEV->LOWER_WR_PROTECT          = 0x00000000UL;
	CDNS_QSPI_DEV->UPPER_WR_PROTECT          = 0x00000000UL;
	CDNS_QSPI_DEV->WR_PROTECT                = 0x00000000UL;
	CDNS_QSPI_DEV->INDIRECT_RD_WATERMARK     = 0x00000000UL;
	CDNS_QSPI_DEV->INDIRECT_RD_START_ADDR    = 0x00000000UL;
	CDNS_QSPI_DEV->INDIRECT_RD_NUM_BYTES     = 0x00000000UL;
	CDNS_QSPI_DEV->INDIRECT_WR_WATERMARK     = 0x00000000UL;
	CDNS_QSPI_DEV->INDIRECT_WR_START_ADDR    = 0x00000000UL;
	CDNS_QSPI_DEV->INDIRECT_WR_NUM_BYTES     = 0x00000000UL;
	CDNS_QSPI_DEV->INDIRECT_RANGE            = 0x00000004UL;
	CDNS_QSPI_DEV->FLASH_CMD_CTRL_MEM        = 0x00000000UL;
	CDNS_QSPI_DEV->FLASH_CMD_CTRL            = 0x00000000UL;
	CDNS_QSPI_DEV->FLASH_CMD_ADDR            = 0x00000000UL;
	CDNS_QSPI_DEV->FLASH_CMD_WR_DATA_LOWER   = 0x00000000UL;
	CDNS_QSPI_DEV->FLASH_CMD_WR_DATA_UPPER   = 0x00000000UL;

	CDNS_QSPI_DEV->CONFIG = CDNS_QSPI_DEFAULT_CONFIG_VALUE;
}

void CDNS_QSPI_ConfigSet(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV, CDNS_QSPI_ConfigTypeDef *Config)
{
	CDNS_QSPI_DEV->CONFIG = CDNS_QSPI_build_config(Config);
}

void CDNS_QSPI_ReadInstructionSet(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV, CDNS_QSPI_ReadInstructionTypeDef *ReadInstruction)
{
	CDNS_QSPI_DEV->DEV_RD_INSTR = CDNS_QSPI_build_read_instruction(ReadInstruction);
}

void CDNS_QSPI_WriteInstructionSet(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV, CDNS_QSPI_WriteInstructionTypeDef *WriteInstruction)
{
	CDNS_QSPI_DEV->DEV_WR_INSTR = CDNS_QSPI_build_write_instruction(WriteInstruction);
}

void CDNS_QSPI_DeviceDelaySet(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV, uint8_t CSSOT, uint8_t CSEOT, uint8_t CSDADS, uint8_t CSDA)
{
	uint32_t deviceDelay = 0;

	deviceDelay |= ((uint32_t)CSSOT << 0);
	deviceDelay |= ((uint32_t)CSEOT << 8);
	deviceDelay |= ((uint32_t)CSDADS << 16);
	deviceDelay |= ((uint32_t)CSDA << 24);

	CDNS_QSPI_DEV->DEV_DELAY = deviceDelay;
}

void CDNS_QSPI_ReadCaptureSet(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV, uint8_t BypassLoopback, uint8_t Delay, uint8_t SampleEdge, uint8_t TxDDRDelay)
{
	uint32_t readCapture = 0;

	readCapture |= ((uint32_t)(BypassLoopback & 0x01U) << CDNS_QSPI_RD_CAPTURE_LOOPBACK_BYPASS_POS);
	readCapture |= ((uint32_t)(Delay & 0x0FU) << CDNS_QSPI_RD_CAPTURE_DELAY_POS);
	readCapture |= ((uint32_t)(SampleEdge & 0x01U) << CDNS_QSPI_RD_CAPTURE_SAMPLE_EDGE_POS);
	readCapture |= ((uint32_t)(TxDDRDelay & 0x0FU) << CDNS_QSPI_RD_CAPTURE_TX_DDR_DELAY_POS);

	CDNS_QSPI_DEV->RD_DATA_CAPTURE = readCapture;
}

void CDNS_QSPI_DeviceSizeSet(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV, CDNS_QSPI_DeviceSizeTypeDef *DeviceSize)
{
	CDNS_QSPI_DEV->DEV_SIZE = CDNS_QSPI_build_device_size(DeviceSize);
}

void CDNS_QSPI_SRAMPartitionSet(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV, uint32_t SRAMPartition)
{
	CDNS_QSPI_DEV->SRAM_PARTITION = SRAMPartition;
}

void CDNS_QSPI_IndirectAHBTriggerSet(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV, uint32_t TriggerAddress)
{
	CDNS_QSPI_DEV->INDIRECT_AHB_TRIGGER_ADDR = TriggerAddress;
}

void CDNS_QSPI_DMAConfigSet(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV, uint8_t SingleRequestSize, uint8_t BurstRequestSize)
{
	uint32_t dmaConfig = 0;

	dmaConfig |= ((uint32_t)(SingleRequestSize & 0x0FU) << 0);
	dmaConfig |= ((uint32_t)(BurstRequestSize & 0x0FU) << 8);

	CDNS_QSPI_DEV->DMA_PERIPHERAL_CONFIG = dmaConfig;
}

void CDNS_QSPI_RemapSet(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV, uint32_t RemapAddress)
{
	CDNS_QSPI_DEV->REMAP_ADDR = RemapAddress;
}

void CDNS_QSPI_ModeBitsSet(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV, uint8_t ModeBits)
{
	CDNS_QSPI_DEV->MODE_BIT = (uint32_t)ModeBits;
}

void CDNS_QSPI_TXThresholdSet(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV, uint16_t Threshold)
{
	CDNS_QSPI_DEV->TX_THRESHOLD = (uint32_t)Threshold;
}

void CDNS_QSPI_RXThresholdSet(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV, uint16_t Threshold)
{
	CDNS_QSPI_DEV->RX_THRESHOLD = (uint32_t)Threshold;
}

void CDNS_QSPI_WriteCompletionSet(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV, uint32_t WriteCompletion)
{
	CDNS_QSPI_DEV->WR_COMPLETION_CTRL = WriteCompletion;
}

void CDNS_QSPI_PollingExpirationSet(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV, uint32_t PollingExpiration)
{
	CDNS_QSPI_DEV->POLLING_EXPIRATION = PollingExpiration;
}

uint32_t CDNS_QSPI_InterruptStatusGet(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV)
{
	return CDNS_QSPI_DEV->INTERRUPT_STATUS;
}

void CDNS_QSPI_InterruptStatusClear(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV, uint32_t InterruptStatus)
{
	CDNS_QSPI_DEV->INTERRUPT_STATUS = InterruptStatus;
}

uint32_t CDNS_QSPI_InterruptMaskGet(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV)
{
	return CDNS_QSPI_DEV->INTERRUPT_MASK;
}

void CDNS_QSPI_InterruptMaskSet(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV, uint32_t InterruptMask)
{
	CDNS_QSPI_DEV->INTERRUPT_MASK = InterruptMask;
}

uint16_t CDNS_QSPI_IndirectReadFillLevelGet(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV)
{
	return (uint16_t)(CDNS_QSPI_DEV->SRAM_FILL_LEVEL & 0xFFFFUL);
}

uint16_t CDNS_QSPI_IndirectWriteFillLevelGet(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV)
{
	return (uint16_t)((CDNS_QSPI_DEV->SRAM_FILL_LEVEL >> 16) & 0xFFFFUL);
}

void CDNS_QSPI_LowerWriteProtectSet(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV, uint32_t LowerWriteProtect)
{
	CDNS_QSPI_DEV->LOWER_WR_PROTECT = LowerWriteProtect;
}

void CDNS_QSPI_UpperWriteProtectSet(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV, uint32_t UpperWriteProtect)
{
	CDNS_QSPI_DEV->UPPER_WR_PROTECT = UpperWriteProtect;
}

void CDNS_QSPI_WriteProtectSet(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV, uint32_t WriteProtect)
{
	CDNS_QSPI_DEV->WR_PROTECT = WriteProtect;
}

void CDNS_QSPI_IndirectReadSetup(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV, uint32_t StartAddress, uint32_t NumberBytes, uint16_t Watermark)
{
	CDNS_QSPI_DEV->INDIRECT_RD_START_ADDR = StartAddress;
	CDNS_QSPI_DEV->INDIRECT_RD_NUM_BYTES = NumberBytes;
	CDNS_QSPI_DEV->INDIRECT_RD_WATERMARK = (uint32_t)Watermark;
}

void CDNS_QSPI_IndirectReadStart(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV)
{
	CDNS_QSPI_DEV->INDIRECT_RD_CTRL = (0x01UL << CDNS_QSPI_INDIRECT_CTRL_START_POS);
}

void CDNS_QSPI_IndirectReadCancel(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV)
{
	CDNS_QSPI_DEV->INDIRECT_RD_CTRL = (0x01UL << CDNS_QSPI_INDIRECT_CTRL_CANCEL_POS);
}

uint32_t CDNS_QSPI_IndirectReadBusy(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV)
{
	return ((CDNS_QSPI_DEV->INDIRECT_RD_CTRL >> CDNS_QSPI_INDIRECT_CTRL_BUSY_POS) & 0x01UL);
}

uint32_t CDNS_QSPI_IndirectReadDone(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV)
{
	return ((CDNS_QSPI_DEV->INDIRECT_RD_CTRL >> CDNS_QSPI_INDIRECT_CTRL_DONE_POS) & 0x01UL);
}

void CDNS_QSPI_IndirectReadDoneClear(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV)
{
	CDNS_QSPI_DEV->INDIRECT_RD_CTRL = (0x01UL << CDNS_QSPI_INDIRECT_CTRL_DONE_POS);
}

uint32_t CDNS_QSPI_IndirectReadDoneCount(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV)
{
	return ((CDNS_QSPI_DEV->INDIRECT_RD_CTRL >> CDNS_QSPI_INDIRECT_CTRL_DONE_COUNT_POS) & 0x03UL);
}

void CDNS_QSPI_IndirectWriteSetup(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV, uint32_t StartAddress, uint32_t NumberBytes, uint16_t Watermark)
{
	CDNS_QSPI_DEV->INDIRECT_WR_START_ADDR = StartAddress;
	CDNS_QSPI_DEV->INDIRECT_WR_NUM_BYTES = NumberBytes;
	CDNS_QSPI_DEV->INDIRECT_WR_WATERMARK = (uint32_t)Watermark;
}

void CDNS_QSPI_IndirectWriteStart(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV)
{
	CDNS_QSPI_DEV->INDIRECT_WR_CTRL = (0x01UL << CDNS_QSPI_INDIRECT_CTRL_START_POS);
}

void CDNS_QSPI_IndirectWriteCancel(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV)
{
	CDNS_QSPI_DEV->INDIRECT_WR_CTRL = (0x01UL << CDNS_QSPI_INDIRECT_CTRL_CANCEL_POS);
}

uint32_t CDNS_QSPI_IndirectWriteBusy(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV)
{
	return ((CDNS_QSPI_DEV->INDIRECT_WR_CTRL >> CDNS_QSPI_INDIRECT_CTRL_BUSY_POS) & 0x01UL);
}

uint32_t CDNS_QSPI_IndirectWriteDone(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV)
{
	return ((CDNS_QSPI_DEV->INDIRECT_WR_CTRL >> CDNS_QSPI_INDIRECT_CTRL_DONE_POS) & 0x01UL);
}

void CDNS_QSPI_IndirectWriteDoneClear(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV)
{
	CDNS_QSPI_DEV->INDIRECT_WR_CTRL = (0x01UL << CDNS_QSPI_INDIRECT_CTRL_DONE_POS);
}

uint32_t CDNS_QSPI_IndirectWriteDoneCount(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV)
{
	return ((CDNS_QSPI_DEV->INDIRECT_WR_CTRL >> CDNS_QSPI_INDIRECT_CTRL_DONE_COUNT_POS) & 0x03UL);
}

void CDNS_QSPI_IndirectRangeSet(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV, uint8_t IndirectRangeWidth)
{
	CDNS_QSPI_DEV->INDIRECT_RANGE = (uint32_t)(IndirectRangeWidth & 0x0FU);
}

void CDNS_QSPI_STIGMemoryConfig(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV, uint8_t ReadDataByte, uint8_t ReadDataBytes, uint16_t MemoryBankAddress)
{
	uint32_t memoryConfig = 0;

	memoryConfig |= ((uint32_t)ReadDataByte << CDNS_QSPI_STIG_MEM_READ_DATA_POS);
	memoryConfig |= ((uint32_t)(ReadDataBytes & 0x07U) << CDNS_QSPI_STIG_MEM_READ_BYTES_POS);
	memoryConfig |= ((uint32_t)(MemoryBankAddress & 0x01FFU) << CDNS_QSPI_STIG_MEM_BANK_ADDR_POS);

	CDNS_QSPI_DEV->FLASH_CMD_CTRL_MEM = memoryConfig;
}

void CDNS_QSPI_STIGMemoryRequest(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV)
{
	CDNS_QSPI_DEV->FLASH_CMD_CTRL_MEM |= (0x01UL << CDNS_QSPI_STIG_MEM_REQ_POS);
}

uint32_t CDNS_QSPI_STIGMemoryBusy(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV)
{
	return ((CDNS_QSPI_DEV->FLASH_CMD_CTRL_MEM >> CDNS_QSPI_STIG_MEM_REQ_BUSY_POS) & 0x01UL);
}

void CDNS_QSPI_STIGMemoryWaitDone(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV)
{
	while((CDNS_QSPI_DEV->FLASH_CMD_CTRL_MEM & (0x01UL << CDNS_QSPI_STIG_MEM_REQ_POS)) != 0U)
	{
	}

	while(CDNS_QSPI_STIGMemoryBusy(CDNS_QSPI_DEV) != 0U)
	{
	}
}

uint8_t CDNS_QSPI_STIGMemoryReadByte(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV)
{
	return (uint8_t)((CDNS_QSPI_DEV->FLASH_CMD_CTRL_MEM >> CDNS_QSPI_STIG_MEM_READ_DATA_POS) & 0xFFUL);
}

void CDNS_QSPI_STIGCommandSet(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV, CDNS_QSPI_STIG_CommandTypeDef *STIGCommand)
{
	CDNS_QSPI_DEV->FLASH_CMD_ADDR = STIGCommand->Address;
	CDNS_QSPI_DEV->FLASH_CMD_CTRL = CDNS_QSPI_build_stig_command(STIGCommand);
}

void CDNS_QSPI_STIGExecute(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV)
{
	CDNS_QSPI_DEV->FLASH_CMD_CTRL |= (0x01UL << CDNS_QSPI_STIG_EXECUTE_POS);
}

uint32_t CDNS_QSPI_STIGBusy(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV)
{
	return ((CDNS_QSPI_DEV->FLASH_CMD_CTRL >> CDNS_QSPI_STIG_BUSY_POS) & 0x01UL);
}

void CDNS_QSPI_STIGWaitDone(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV)
{
	while((CDNS_QSPI_DEV->FLASH_CMD_CTRL & (0x01UL << CDNS_QSPI_STIG_EXECUTE_POS)) != 0U)
	{
	}

	while(CDNS_QSPI_STIGBusy(CDNS_QSPI_DEV) != 0U)
	{
	}
}

void CDNS_QSPI_STIGWriteDataSet(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV, uint8_t *WriteBuffer, uint32_t numByte)
{
	if(numByte > 8U)
	{
		numByte = 8U;
	}

	CDNS_QSPI_DEV->FLASH_CMD_WR_DATA_LOWER = CDNS_QSPI_pack_data_word(WriteBuffer, 0U, numByte);
	CDNS_QSPI_DEV->FLASH_CMD_WR_DATA_UPPER = CDNS_QSPI_pack_data_word(WriteBuffer, 4U, numByte);
}

void CDNS_QSPI_STIGReadDataGet(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV, uint8_t *ReadBuffer, uint32_t numByte)
{
	if(numByte > 8U)
	{
		numByte = 8U;
	}

	CDNS_QSPI_unpack_data_word(CDNS_QSPI_DEV->FLASH_CMD_RD_DATA_LOWER, ReadBuffer, 0U, numByte);
	CDNS_QSPI_unpack_data_word(CDNS_QSPI_DEV->FLASH_CMD_RD_DATA_UPPER, ReadBuffer, 4U, numByte);
}

void CDNS_QSPI_STIGWrite(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV, CDNS_QSPI_STIG_CommandTypeDef *STIGCommand, uint8_t *WriteBuffer, uint32_t numByte)
{
	CDNS_QSPI_STIG_CommandTypeDef localCommand;

	localCommand = *STIGCommand;

	if(numByte > 8U)
	{
		numByte = 8U;
	}

	if(numByte != 0U)
	{
		localCommand.WriteDataEnable = 1U;
		localCommand.WriteDataBytes = (uint8_t)numByte;
		CDNS_QSPI_STIGWriteDataSet(CDNS_QSPI_DEV, WriteBuffer, numByte);
	}
	else
	{
		localCommand.WriteDataEnable = 0U;
		localCommand.WriteDataBytes = 0U;
	}

	CDNS_QSPI_STIGCommandSet(CDNS_QSPI_DEV, &localCommand);
	CDNS_QSPI_STIGExecute(CDNS_QSPI_DEV);
	CDNS_QSPI_STIGWaitDone(CDNS_QSPI_DEV);
}

void CDNS_QSPI_STIGRead(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV, CDNS_QSPI_STIG_CommandTypeDef *STIGCommand, uint8_t *ReadBuffer, uint32_t numByte)
{
	CDNS_QSPI_STIG_CommandTypeDef localCommand;

	localCommand = *STIGCommand;

	if(numByte > 8U)
	{
		numByte = 8U;
	}

	if(numByte != 0U)
	{
		localCommand.ReadDataEnable = 1U;
		localCommand.ReadDataBytes = (uint8_t)numByte;
	}
	else
	{
		localCommand.ReadDataEnable = 0U;
		localCommand.ReadDataBytes = 0U;
	}

	CDNS_QSPI_STIGCommandSet(CDNS_QSPI_DEV, &localCommand);
	CDNS_QSPI_STIGExecute(CDNS_QSPI_DEV);
	CDNS_QSPI_STIGWaitDone(CDNS_QSPI_DEV);

	if(numByte != 0U)
	{
		CDNS_QSPI_STIGReadDataGet(CDNS_QSPI_DEV, ReadBuffer, numByte);
	}
}

uint32_t CDNS_QSPI_PollingFlashStatusGet(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV)
{
	return CDNS_QSPI_DEV->POLLING_FLASH_STATUS;
}

uint32_t CDNS_QSPI_ModuleIDGet(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV)
{
	return CDNS_QSPI_DEV->MODULE_ID;
}
