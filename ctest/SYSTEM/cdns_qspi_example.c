/*
 * CDNS QSPI bare-metal example
 *
 * Replace CDNS_QSPI_EXAMPLE_BASE_ADDR with the real controller base address.
 * If CDNS_QSPI_EXAMPLE_PROGRAM_EN is set to 1, make sure the target page is
 * already erased before running the example.
 */

#include "../../include/uvm_test_lib.h"
#include "../../include/cdns_qspi.h"
#include "../../include/panpu.h"

#ifndef CDNS_QSPI_EXAMPLE_BASE_ADDR
#ifdef QSPI_R_BASE
#define CDNS_QSPI_EXAMPLE_BASE_ADDR       QSPI_R_BASE
#else
#define CDNS_QSPI_EXAMPLE_BASE_ADDR       0x40000000UL
#endif
#endif

#define CDNS_QSPI_EXAMPLE_TEST_ADDR       0x00010000UL
#define CDNS_QSPI_EXAMPLE_PROGRAM_EN      0U
#define CDNS_QSPI_EXAMPLE_TRANSFER_BYTES  8U
#define CDNS_QSPI_EXAMPLE_TIMEOUT         1000000UL

#define CDNS_QSPI_FLASH_CMD_READ_ID       0x9FU
#define CDNS_QSPI_FLASH_CMD_READ_STATUS   0x05U
#define CDNS_QSPI_FLASH_CMD_WRITE_ENABLE  0x06U
#define CDNS_QSPI_FLASH_CMD_PAGE_PROGRAM  0x02U
#define CDNS_QSPI_FLASH_CMD_READ_DATA     0x03U

#define CDNS_QSPI_FLASH_STATUS_WIP_MASK   0x01U

static CDNS_QSPI_TypeDef * const g_CDNS_QSPI_DEV = (CDNS_QSPI_TypeDef *)CDNS_QSPI_EXAMPLE_BASE_ADDR;

uint8_t  g_CDNS_QSPI_ExampleJedecID[3] = {0};
uint8_t  g_CDNS_QSPI_ExampleFlashStatus = 0;
uint8_t  g_CDNS_QSPI_ExampleTxBuffer[CDNS_QSPI_EXAMPLE_TRANSFER_BYTES] =
{
	0x11U, 0x22U, 0x33U, 0x44U, 0x55U, 0x66U, 0x77U, 0x88U
};
uint8_t  g_CDNS_QSPI_ExampleRxBuffer[CDNS_QSPI_EXAMPLE_TRANSFER_BYTES] = {0};
uint32_t g_CDNS_QSPI_ExampleCompareError = 0;
uint32_t g_CDNS_QSPI_ExampleStep = 0;
uint32_t g_CDNS_QSPI_ExampleModuleID = 0;
uint32_t g_CDNS_QSPI_ExampleConfig = 0;
uint32_t g_CDNS_QSPI_ExampleErrorCode = 0;

void SystemInit(void) {}

static void CDNS_QSPI_ExampleSTIGCommandReset(CDNS_QSPI_STIG_CommandTypeDef *STIGCommand)
{
	STIGCommand->CommandCode = 0x00U;
	STIGCommand->ReadDataEnable = 0x00U;
	STIGCommand->ReadDataBytes = 0x00U;
	STIGCommand->AddressEnable = 0x00U;
	STIGCommand->ModeBitEnable = 0x00U;
	STIGCommand->AddressBytes = 0x00U;
	STIGCommand->WriteDataEnable = 0x00U;
	STIGCommand->WriteDataBytes = 0x00U;
	STIGCommand->DummyCycles = 0x00U;
	STIGCommand->MemoryBankEnable = 0x00U;
	STIGCommand->Address = 0x00000000UL;
}

static int CDNS_QSPI_ExampleWaitIdle(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV)
{
	uint32_t timeout = CDNS_QSPI_EXAMPLE_TIMEOUT;

	while(CDNS_QSPI_is_idle(CDNS_QSPI_DEV) == 0U)
	{
		if(timeout == 0U)
		{
			return -1;
		}
		timeout--;
	}

	return 0;
}

static int CDNS_QSPI_ExampleWaitSTIGDone(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV)
{
	uint32_t timeout = CDNS_QSPI_EXAMPLE_TIMEOUT;

	while((CDNS_QSPI_DEV->FLASH_CMD_CTRL & (0x01UL << CDNS_QSPI_STIG_EXECUTE_POS)) != 0U)
	{
		if(timeout == 0U)
		{
			return -1;
		}
		timeout--;
	}

	timeout = CDNS_QSPI_EXAMPLE_TIMEOUT;
	while(CDNS_QSPI_STIGBusy(CDNS_QSPI_DEV) != 0U)
	{
		if(timeout == 0U)
		{
			return -1;
		}
		timeout--;
	}

	return 0;
}

static int CDNS_QSPI_ExampleSTIGReadTimed(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV,
                                          CDNS_QSPI_STIG_CommandTypeDef *STIGCommand,
                                          uint8_t *ReadBuffer,
                                          uint32_t numByte)
{
	CDNS_QSPI_STIG_CommandTypeDef localCommand = *STIGCommand;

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
	if(CDNS_QSPI_ExampleWaitSTIGDone(CDNS_QSPI_DEV) != 0)
	{
		return -1;
	}

	if(numByte != 0U)
	{
		CDNS_QSPI_STIGReadDataGet(CDNS_QSPI_DEV, ReadBuffer, numByte);
	}

	return 0;
}

static int CDNS_QSPI_ExampleSTIGWriteTimed(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV,
                                           CDNS_QSPI_STIG_CommandTypeDef *STIGCommand,
                                           uint8_t *WriteBuffer,
                                           uint32_t numByte)
{
	CDNS_QSPI_STIG_CommandTypeDef localCommand = *STIGCommand;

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
	return CDNS_QSPI_ExampleWaitSTIGDone(CDNS_QSPI_DEV);
}

static int CDNS_QSPI_ExampleInit(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV)
{
	CDNS_QSPI_ReadInstructionTypeDef readInstruction;
	CDNS_QSPI_WriteInstructionTypeDef writeInstruction;
	CDNS_QSPI_DeviceSizeTypeDef deviceSize;

	CDNS_QSPI_initial(CDNS_QSPI_DEV);

	readInstruction.ReadOpcode = CDNS_QSPI_FLASH_CMD_READ_DATA;
	readInstruction.InstructionType = CDNS_QSPI_INSTR_STD;
	readInstruction.AddressType = CDNS_QSPI_TRANSFER_STD;
	readInstruction.DataType = CDNS_QSPI_TRANSFER_STD;
	readInstruction.ModeBitEnable = 0x00U;
	readInstruction.DummyClocks = 0x00U;
	readInstruction.DDREnable = 0x00U;
	CDNS_QSPI_ReadInstructionSet(CDNS_QSPI_DEV, &readInstruction);

	writeInstruction.WriteOpcode = CDNS_QSPI_FLASH_CMD_PAGE_PROGRAM;
	writeInstruction.AddressType = CDNS_QSPI_TRANSFER_STD;
	writeInstruction.DataType = CDNS_QSPI_TRANSFER_STD;
	writeInstruction.DummyClocks = 0x00U;
	writeInstruction.WELDisable = 0x00U;
	CDNS_QSPI_WriteInstructionSet(CDNS_QSPI_DEV, &writeInstruction);

	deviceSize.NumberAddrBytes = 3U;
	deviceSize.PageSize = 256U;
	deviceSize.BlockSize = 0U;
	deviceSize.ChipSelect0Size = 0U;
	deviceSize.ChipSelect1Size = 0U;
	deviceSize.ChipSelect2Size = 0U;
	deviceSize.ChipSelect3Size = 0U;
	CDNS_QSPI_DeviceSizeSet(CDNS_QSPI_DEV, &deviceSize);

	CDNS_QSPI_ReadCaptureSet(CDNS_QSPI_DEV, 1U, 0U, 0U, 0U);
	CDNS_QSPI_TXThresholdSet(CDNS_QSPI_DEV, 1U);
	CDNS_QSPI_RXThresholdSet(CDNS_QSPI_DEV, 1U);
	return CDNS_QSPI_ExampleWaitIdle(CDNS_QSPI_DEV);
}

static int CDNS_QSPI_ExampleReadID(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV, uint8_t *ReadBuffer)
{
	CDNS_QSPI_STIG_CommandTypeDef stigCommand;

	CDNS_QSPI_ExampleSTIGCommandReset(&stigCommand);
	stigCommand.CommandCode = CDNS_QSPI_FLASH_CMD_READ_ID;
	stigCommand.ReadDataEnable = 1U;
	stigCommand.ReadDataBytes = 3U;

	return CDNS_QSPI_ExampleSTIGReadTimed(CDNS_QSPI_DEV, &stigCommand, ReadBuffer, 3U);
}

static int CDNS_QSPI_ExampleReadStatus(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV, uint8_t *Status)
{
	CDNS_QSPI_STIG_CommandTypeDef stigCommand;

	CDNS_QSPI_ExampleSTIGCommandReset(&stigCommand);
	stigCommand.CommandCode = CDNS_QSPI_FLASH_CMD_READ_STATUS;
	stigCommand.ReadDataEnable = 1U;
	stigCommand.ReadDataBytes = 1U;

	return CDNS_QSPI_ExampleSTIGReadTimed(CDNS_QSPI_DEV, &stigCommand, Status, 1U);
}

static int CDNS_QSPI_ExampleWriteEnable(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV)
{
	CDNS_QSPI_STIG_CommandTypeDef stigCommand;

	CDNS_QSPI_ExampleSTIGCommandReset(&stigCommand);
	stigCommand.CommandCode = CDNS_QSPI_FLASH_CMD_WRITE_ENABLE;

	return CDNS_QSPI_ExampleSTIGWriteTimed(CDNS_QSPI_DEV, &stigCommand, 0, 0U);
}

static int CDNS_QSPI_ExampleWaitFlashReady(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV)
{
	uint8_t flashStatus = CDNS_QSPI_FLASH_STATUS_WIP_MASK;
	uint32_t timeout = CDNS_QSPI_EXAMPLE_TIMEOUT;

	while((flashStatus & CDNS_QSPI_FLASH_STATUS_WIP_MASK) != 0U)
	{
		if(timeout == 0U)
		{
			return -1;
		}
		timeout--;

		if(CDNS_QSPI_ExampleReadStatus(CDNS_QSPI_DEV, &flashStatus) != 0)
		{
			return -1;
		}
	}

	return 0;
}

static int CDNS_QSPI_ExampleReadData(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV, uint32_t Address, uint8_t *ReadBuffer, uint32_t numByte)
{
	CDNS_QSPI_STIG_CommandTypeDef stigCommand;

	if(numByte > 8U)
	{
		numByte = 8U;
	}

	CDNS_QSPI_ExampleSTIGCommandReset(&stigCommand);
	stigCommand.CommandCode = CDNS_QSPI_FLASH_CMD_READ_DATA;
	stigCommand.ReadDataEnable = 1U;
	stigCommand.ReadDataBytes = (uint8_t)numByte;
	stigCommand.AddressEnable = 1U;
	stigCommand.AddressBytes = 3U;
	stigCommand.Address = Address;

	return CDNS_QSPI_ExampleSTIGReadTimed(CDNS_QSPI_DEV, &stigCommand, ReadBuffer, numByte);
}

static int CDNS_QSPI_ExamplePageProgram(CDNS_QSPI_TypeDef *CDNS_QSPI_DEV, uint32_t Address, uint8_t *WriteBuffer, uint32_t numByte)
{
	CDNS_QSPI_STIG_CommandTypeDef stigCommand;

	if(numByte > 8U)
	{
		numByte = 8U;
	}

	CDNS_QSPI_ExampleSTIGCommandReset(&stigCommand);
	stigCommand.CommandCode = CDNS_QSPI_FLASH_CMD_PAGE_PROGRAM;
	stigCommand.AddressEnable = 1U;
	stigCommand.AddressBytes = 3U;
	stigCommand.WriteDataEnable = 1U;
	stigCommand.WriteDataBytes = (uint8_t)numByte;
	stigCommand.Address = Address;

	return CDNS_QSPI_ExampleSTIGWriteTimed(CDNS_QSPI_DEV, &stigCommand, WriteBuffer, numByte);
}

int CDNS_QSPI_ExampleRun(void)
{
#if (CDNS_QSPI_EXAMPLE_PROGRAM_EN == 1U)
	uint32_t byteCnt = 0;
#endif

	g_CDNS_QSPI_ExampleStep = 0x01UL;
	g_CDNS_QSPI_ExampleCompareError = 0U;
	g_CDNS_QSPI_ExampleErrorCode = 0U;
	g_CDNS_QSPI_ExampleModuleID = CDNS_QSPI_ModuleIDGet(g_CDNS_QSPI_DEV);
	g_CDNS_QSPI_ExampleConfig = g_CDNS_QSPI_DEV->CONFIG;

	if(CDNS_QSPI_ExampleInit(g_CDNS_QSPI_DEV) != 0)
	{
		g_CDNS_QSPI_ExampleErrorCode = 0x01UL;
		return -1;
	}
	g_CDNS_QSPI_ExampleConfig = g_CDNS_QSPI_DEV->CONFIG;

	g_CDNS_QSPI_ExampleStep = 0x02UL;
	if(CDNS_QSPI_ExampleReadID(g_CDNS_QSPI_DEV, g_CDNS_QSPI_ExampleJedecID) != 0)
	{
		g_CDNS_QSPI_ExampleErrorCode = 0x02UL;
		return -1;
	}

	g_CDNS_QSPI_ExampleStep = 0x03UL;
	if(CDNS_QSPI_ExampleReadStatus(g_CDNS_QSPI_DEV, &g_CDNS_QSPI_ExampleFlashStatus) != 0)
	{
		g_CDNS_QSPI_ExampleErrorCode = 0x03UL;
		return -1;
	}

#if (CDNS_QSPI_EXAMPLE_PROGRAM_EN == 1U)
	g_CDNS_QSPI_ExampleStep = 0x04UL;
	if(CDNS_QSPI_ExampleWriteEnable(g_CDNS_QSPI_DEV) != 0)
	{
		g_CDNS_QSPI_ExampleErrorCode = 0x04UL;
		return -1;
	}

	g_CDNS_QSPI_ExampleStep = 0x05UL;
	if(CDNS_QSPI_ExamplePageProgram(g_CDNS_QSPI_DEV,
	                                CDNS_QSPI_EXAMPLE_TEST_ADDR,
	                                g_CDNS_QSPI_ExampleTxBuffer,
	                                CDNS_QSPI_EXAMPLE_TRANSFER_BYTES) != 0)
	{
		g_CDNS_QSPI_ExampleErrorCode = 0x05UL;
		return -1;
	}

	g_CDNS_QSPI_ExampleStep = 0x06UL;
	if(CDNS_QSPI_ExampleWaitFlashReady(g_CDNS_QSPI_DEV) != 0)
	{
		g_CDNS_QSPI_ExampleErrorCode = 0x06UL;
		return -1;
	}

	g_CDNS_QSPI_ExampleStep = 0x07UL;
	if(CDNS_QSPI_ExampleReadData(g_CDNS_QSPI_DEV,
	                             CDNS_QSPI_EXAMPLE_TEST_ADDR,
	                             g_CDNS_QSPI_ExampleRxBuffer,
	                             CDNS_QSPI_EXAMPLE_TRANSFER_BYTES) != 0)
	{
		g_CDNS_QSPI_ExampleErrorCode = 0x07UL;
		return -1;
	}

	for(byteCnt = 0; byteCnt < CDNS_QSPI_EXAMPLE_TRANSFER_BYTES; byteCnt++)
	{
		if(g_CDNS_QSPI_ExampleRxBuffer[byteCnt] != g_CDNS_QSPI_ExampleTxBuffer[byteCnt])
		{
			g_CDNS_QSPI_ExampleCompareError++;
		}
	}
#else
	g_CDNS_QSPI_ExampleStep = 0x04UL;
	if(CDNS_QSPI_ExampleReadData(g_CDNS_QSPI_DEV,
	                             CDNS_QSPI_EXAMPLE_TEST_ADDR,
	                             g_CDNS_QSPI_ExampleRxBuffer,
	                             CDNS_QSPI_EXAMPLE_TRANSFER_BYTES) != 0)
	{
		g_CDNS_QSPI_ExampleErrorCode = 0x04UL;
		return -1;
	}
#endif

	g_CDNS_QSPI_ExampleStep = 0x08UL;
	return 0;
}

int main(void)
{
	u16 err_cnt = 0;

	Stm32_Clock_Init(9);

	printf_test("cdns qspi start\n");
	printf_test("base=0x%x\n", (u32)CDNS_QSPI_EXAMPLE_BASE_ADDR);

	if(CDNS_QSPI_ExampleRun() != 0)
	{
		err_cnt = (u16)(g_CDNS_QSPI_ExampleErrorCode & 0xFFFFU);
	}

	printf_test("step=0x%x module=0x%x cfg=0x%x status=0x%x\n",
	            g_CDNS_QSPI_ExampleStep,
	            g_CDNS_QSPI_ExampleModuleID,
	            g_CDNS_QSPI_ExampleConfig,
	            g_CDNS_QSPI_ExampleFlashStatus);
	printf_test("jedec=%x %x %x\n",
	            g_CDNS_QSPI_ExampleJedecID[0],
	            g_CDNS_QSPI_ExampleJedecID[1],
	            g_CDNS_QSPI_ExampleJedecID[2]);
	printf_test("rx=%x %x %x %x %x %x %x %x\n",
	            g_CDNS_QSPI_ExampleRxBuffer[0],
	            g_CDNS_QSPI_ExampleRxBuffer[1],
	            g_CDNS_QSPI_ExampleRxBuffer[2],
	            g_CDNS_QSPI_ExampleRxBuffer[3],
	            g_CDNS_QSPI_ExampleRxBuffer[4],
	            g_CDNS_QSPI_ExampleRxBuffer[5],
	            g_CDNS_QSPI_ExampleRxBuffer[6],
	            g_CDNS_QSPI_ExampleRxBuffer[7]);

	if(err_cnt != 0)
	{
		printf_test("qspi err=0x%x\n", err_cnt);
		uvm_error_index(err_cnt);
	}

	uvm_exit_test();
	while(1)
	{
	}
}

#include "../../include/cdns_qspi.c"
