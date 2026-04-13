#----------------------------------------------------
# EDA SELECT: VCS or IES
# DUMP WAVEFORM?
# CODE COVERAGE?
# ----------------------------------------------------
.SHELLFLAGS := -e -o pipefail -c
export PROJ_HOME=../../../../
EDA					?= VCS
RANDOM     		 	= `od -An -N2 -i /dev/random | tr -d ' '`
SEED				?= 12345
REPEAT_NUM			?= 1
REGRESS				?= 0
MINI				?= 0
REGRESS_DIR			?= regress_$(shell date +%Y%m%d_%H%M%S)

TESTLIST			?= test_list
TEST_PLUSARGS 		?=
CM					?= 0
VERBOSITY			?= UVM_LOW
DEFINES				?= default
TB_DEFINES			:= +define+ARM_DISABLE_EMA_CHECK
TARMAC              := yes
DUT_DEFINES			?=
VERDI_TOP			?= -top tb_top
#VERDI_TOP			?= -top thinker_lilm 

FREQ 			    ?= 72m

CORNER				?= wc
ZD_SIM				?= 0
GATESIM_DEF		    ?=
BOOT_MODE			?= itm

TEST_DEFINES 		:= +define+${DEFINES}
FUNC_MODE			?= default
SIM_MODE			?= rtl
NOCMP				?= 0
CONLY               ?= 0
DUMP				?= 1
RTLFLIST		        ?= ${PANPU_SIM}/nic_system/panpu_sim.lst
include global_tools.mk

CLK_FREQ_NAME ?= CLK_FREQ_500M
SIM_MODE_DIR  := 500M
#ifeq (${FREQ}, 192m)
#TEST_DEFINES  += +define+CLK_FREQ_192M
#CLK_FREQ_NAME := CLK_FREQ_192M
#SIM_MODE_DIR  := 192M
#endif



ifeq (${CM}, 1)
	CMDIR := -cm_dir ../cov.vdb
else
	CMDIR := 
endif

ifeq (${SIM_MODE}, gate)
	SIM_MODE_DIR :=${SIM_MODE_DIR}_gate_${CORNER}
else
	SIM_MODE_DIR :=${SIM_MODE_DIR}_rtl
endif

ifeq (${UPF},1)
	SIM_MODE_DIR :=${SIM_MODE_DIR}_upf
endif

ifeq (${UPF},pg)
	SIM_MODE_DIR :=${SIM_MODE_DIR}_pg
endif

ifeq (${MIXSIM},1)
	SIM_MODE_DIR :=${SIM_MODE_DIR}_mixsim
endif

ifeq (${VBAT},1)
	SIM_MODE_DIR :=${SIM_MODE_DIR}_vbat
endif

ifeq (${REGRESS}, 1)
	DUMP		:=0
endif

ifeq (${TARMAC},yes)
TB_DEFINES    += +define+CM7_TARMAC +define+CM7_TARMAC_DPI
VCS_COM_OPTS += -sverilog ${TARMACDIR}/lib64/cm7_tarmac_dpi.so
VCS_SIM_OPTS += -sverilog ${TARMACDIR}/lib64/cm7_tarmac_dpi.so
export CM7_TARMAC_ENABLE = *u_cortexm7*=always:never
export CM7_TARMAC_EXEC = @DECODER@ -f @FILENAME@
export CM7_TARMAC_DECODER  = ${TARMACDIR}/bin/cm7_tarmac_decode
export CM7_TARMAC_FILENAME = ${HEXDIR}/tarmac_dbg_drv.log
export CM7_TARMAC_TIME_UNIT=ns
export CM7_TARMAC_TIME_SCALE=1E-3
endif

#DUT_DEFINES   := +define+CORTEX_M7_VERIFICATION 
TB_FILES 	  :=  ${TBDIR}/tb_uvm_pkg.sv -f ${TBDIR}/tb.f +incdir+${TBDIR}

ifeq (${FUNC_MODE}, tim2)
  TEST_DEFINES += +define+TIM2_TEST 
endif

ifeq (${FUNC_MODE}, actim)
  TEST_DEFINES += +define+ACTIM_TEST 
endif

ifeq (${FUNC_MODE}, sdio)
    TEST_DEFINES += +define+SDIO_TEST
	TEST_DEFINES += +define+UVM_DISABLE_AUTO_ITEM_RECORDING +define+UVM_PACKER_MAX_BYTES=150000 +define+SVT_MEM_MAX_DATA_WIDTH=4096
	TB_FILES += +incdir+${TBDIR}/emmc_sd_example/include/verilog
	TB_FILES += +incdir+${TBDIR}/emmc_sd_example/include/sverilog
	TB_FILES += +incdir+${TBDIR}/emmc_sd_example/src/verilog/vcs
	TB_FILES += +incdir+${TBDIR}/emmc_sd_example/src/sverilog/vcs
endif

ifeq (${FUNC_MODE}, gpio)
	TEST_DEFINES += +define+GPIO_TEST
endif

ifeq (${FUNC_MODE}, afio_in)
	TEST_DEFINES += +define+GPIO_TEST+AFIO_IN
endif

ifeq (${FUNC_MODE}, afio_out)
	TEST_DEFINES += +define+GPIO_TEST+AFIO_OUT
endif

ifeq (${FUNC_MODE}, fsmc_nor)
	TEST_DEFINES += +define+FSMC_TEST
	TEST_DEFINES += +define+FSMC_NOR_TEST
	TB_FILES += ${TBDIR}/fsmc_model/fsmc_ahb_if.sv ${TBDIR}/fsmc_model/nor_model.sv ${TBDIR}/fsmc_model/nor_if.sv +incdir+${TBDIR}/fsmc_model
endif

ifeq (${FUNC_MODE}, fsmc_nand)
	TEST_DEFINES += +define+FSMC_TEST
	TEST_DEFINES += +define+FSMC_NAND_TEST
	TB_FILES += ${TBDIR}/fsmc_model/fsmc_ahb_if.sv ${TBDIR}/fsmc_model/nand_model.sv ${TBDIR}/fsmc_model/nand_if.sv +incdir+${TBDIR}/fsmc_model
endif

ifeq (${FUNC_MODE}, i2c)
	TEST_DEFINES += +define+I2C_TEST
endif

ifeq (${FUNC_MODE}, i2c_vip)
	TEST_DEFINES += +define+I2C_VIP_TEST
endif

ifeq (${FUNC_MODE}, spi)
	TEST_DEFINES += +define+SPI_TEST
endif

ifeq (${FUNC_MODE}, usart)
	TEST_DEFINES += +define+USART_TEST
endif

ifeq (${FUNC_MODE}, uart_vip)
	VCS_SIM_OPT += +svt_debug_opts
        export SLI_DEBUG_SERVER = file
	TEST_DEFINES += +define+USART_VIP+SVT_UART
	TB_FILES += +incdir+/tools/eda/synopsys/dw_home/vip/svt/uart_svt/latest/examples/sverilog/tb_uart_svt_uvm_intermediate_sys/env/
	TB_FILES += +incdir+/tools/eda/synopsys/dw_home/vip/svt/uart_svt/latest/examples/sverilog/tb_uart_svt_uvm_basic_program_sys/env/
	TB_FILES += +incdir+/tools/eda/synopsys/dw_home/vip/svt/common/O-2018.09/sverilog/include/
	TB_FILES += +incdir+/tools/eda/synopsys/dw_home/vip/svt/common/O-2018.09/sverilog/src/vcs/
	TB_FILES += +incdir+$(PROJ_HOME)/tb/uart_vip/include/sverilog \
                    +incdir+$(PROJ_HOME)/tb/uart_vip/src/sverilog/vcs \
                    +incdir+$(PROJ_HOME)/tb/uart_vip/src/verilog/vcs \
                    +incdir+$(PROJ_HOME)/tb/uart_vip/include/verilog \

endif

ifeq (${SIM_MODE}, rtl)
	TEST_DEFINES += 
	TB_FILES += +incdir+${TBDIR}/user_models
	TB_FILES += ${TBDIR}/user_models/XT25F128F.v
	TB_FILES += ${TBDIR}/cpu_uart_capture.v
endif


ifeq (${FUNC_MODE}, can)
	TEST_DEFINES += +define+CAN_TEST
endif

ifeq (${FUNC_MODE}, usb)
	TEST_DEFINES += +define+USB_TEST
	TB_FILES += ${UVCDIR}/svt_usb/usb_uvm_pkg.sv
	TB_FILES += +incdir+${UVCDIR}/svt_usb/connection
endif

ifeq (${FUNC_MODE}, dbg)
	TEST_DEFINES += +define+DBG_TEST
endif

ifeq (${FUNC_MODE}, exti)
	TEST_DEFINES += +define+EXTI_TEST
endif

ifeq (${FUNC_MODE}, pwr)
	TEST_DEFINES += +define+PWR_TEST
endif

ifeq (${FUNC_MODE}, dac)
	TEST_DEFINES += +define+DAC_TEST
endif

ifeq (${FUNC_MODE}, can)
	TEST_DEFINES += +define+CAN_TEST
endif

ifeq (${FUNC_MODE}, tim25)
	TEST_DEFINES += +define+TIM25_TEST
endif

ifeq (${FUNC_MODE}, tim914)
	TEST_DEFINES += +define+TIM914_TEST
endif

ifneq (${CTEST},)
  TEST_PLUSARGS = +ctest=${CTEST}  
endif

TEST_PLUSARGS += +${BOOT_MODE}

TEST_PLUSARGS += +uvm_set_verbosity=uvm_test_top.ahb_system_env*,_ALL_,UVM_NONE,time,0

.PHONY:  clean clean_all clean_hex regress gen_report gen_cov dve help verdi verdikdb build testlist
.DEFAULT_GOAL := default

ifeq (${SIM_MODE}, gate)
ifeq (${UPF},pg)
GATESIM_DEF := +define+GATESIM +define+SIM_PG +sdfverbose
DUTFILES		:= -f ${GATEDIR}/gate_sim_pg.f
else
GATESIM_DEF := +define+GATESIM +sdfverbose
DUTFILES		:= -f ${GATEDIR}/gate_sim.f
endif
GATESIM_DEF += -negdelay +neg_tchk +optconfigfile+${GATEDIR}/no_timing.cfg +optconfigfile+${GATEDIR}/no_timing_gpio_lat.cfg
endif

ifeq (${SIM_MODE}, rtl)
GATESIM_DEF :=
#DUTFILES			:= -f ${RTLFLIST}  +incdir+${PANPU_HOME}/AXI512_itf_cache/src_axi64to256/src +optconfigfile+${SIMDIR}/specify.cfg +define+RTL_BEHAVIOR_DLY_MODEL
DUTFILES			:= -f ${PANPU_SIM}/nic_system/panpu_sim_itf.lst
#else
#DUTFILES			:= -f ${RTLFLIST} 
#endif
VCS_TIMING_ARGS += +nospecify +notimingchecks +delay_mode_zero
endif

ifeq (${SIM_MODE}, fpga)
GATESIM_DEF :=
DUTFILES			:= -f ${PROJ_HOME}/design_fpga.f -f ${PROJ_HOME}/digital/verilog_model_fpga.f  +optconfigfile+${SIMDIR}/specify.cfg
endif

ifeq (${SIM_MODE}, gate)
ifeq (${CORNER}, zd)
GATESIM_DEF += +no_notifier +delay_mode_zero +define+ZD_SIM
else
VCS_TIMING_ARGS :=
ifeq (${CORNER}, wc)
GATESIM_DEF += +define+WC +maxdelays
endif
ifeq (${CORNER}, bc)
GATESIM_DEF += +define+BC +mindelays
endif
ifeq (${CORNER}, tc)
GATESIM_DEF += +define+TC +maxdelays 
endif
endif
endif

ifeq (${DUMP}, 1)
	VCS_SIM_OPT += -ucli -do ${SIMDIR}/wave.do +fsdbfile+debussy.fsdb +UVM_VERDI_TRACE=HIER +UVM_VERDI_TRACE=RAL
endif

ifeq (${MINI}, 1)
REGRESS_LIST	:= run_regress_mini 
else
REGRESS_LIST	:= run_regress 
endif

${EDA}_DEP			:= ${COMDIR}/simv_${FUNC_MODE}_${DEFINES}_${SIM_MODE_DIR}
${EDA}_EXECUTABLE	:= ${COMDIR}/simv_${FUNC_MODE}_${DEFINES}_${SIM_MODE_DIR}

HEXDIR         := ${OUTDIR}/${MAKECMDGOALS}_${SEED}_${CTEST}_${BOOT_MODE}_${SIM_MODE_DIR}
WVDIR         := ${OUTDIR}/${SVTEST}_${SEED}_${CTEST}_${BOOT_MODE}_${SIM_MODE_DIR}

ifneq (${BOOT_MODE}, nc)
HEX_FILE        := ${OUTDIR}/${MAKECMDGOALS}_${SEED}_${CTEST}_${BOOT_MODE}_${SIM_MODE_DIR}/${CTEST}.${BOOT_MODE}.hex
else
HEX_FILE        :=
endif
vpath %.o ${HEXDIR}
LD_FILE = panpu_${BOOT_MODE}.ld

INT_VEC = VECT_TAB_DEFAULT
ifeq (${BOOT_MODE}, flash)
INT_VEC = VECT_TAB_FLASH
endif
ifeq (${BOOT_MODE}, sram)
INT_VEC = VECT_TAB_RAM
endif
ifeq (${BOOT_MODE}, system)
INT_VEC = VECT_TAB_SYS
endif


ifeq (${CTEST}, panpu_dhry_test)
On_STR = -O3
endif
ifeq (${CTEST}, panpu_coremark_test)
On_STR = -O3
endif
ifeq (${CTEST}, panpu_sin_cos_test)
On_STR = -Ofast
endif
ifeq (${CTEST}, panpu_fir_test)
On_STR = -Ofast
endif
ifeq (${CTEST}, panpu_product_test)
On_STR = -Ofast
endif


CFLAGS = -g -D $(SRAM_NAME) -D $(CLK_FREQ_NAME) -D ${INT_VEC} -DOn_STR=\"$(On_STR)\" -D ARM_MATH_CM7

ifneq (${BOOT_MODE}, system)
CPUFLAGS = -mthumb -mcpu=cortex-m7 -mfpu=vfpv4-d16 -mfloat-abi=hard $(On_STR)
LDFLAGS = -T ${GCCDIR}/include/${LD_FILE} -specs=nosys.specs -static -Wl,-cref,-u,Reset_Handler -Wl,--gc-sections -Wl,--defsym=malloc_getpagesize_P=0x80 -Wl,--start-group -lc -lm -Wl,--end-group -L${GCCDIR}/lib 
else#Reduce the volume of hex 
CPUFLAGS = -mthumb -mcpu=cortex-m7 -mfpu=vfpv4-d16 -mfloat-abi=hard \
           -Os -ffunction-sections -fdata-sections -fomit-frame-pointer \
           -fno-unroll-loops -fmerge-constants -fno-common

LDFLAGS = -T ${GCCDIR}/include/${LD_FILE} \
          -specs=nosys.specs --specs=nano.specs \
          -Wl,--gc-sections \
          -Wl,--defsym=malloc_getpagesize_P=0x80 \
          -Wl,--start-group -lc -lm -Wl,--end-group
endif

CORE_OBJECT  = delay.o sys.o uvm_test_lib.o dw_apb_uart.o  systick_lib.o
START_OBJECT = panpu_boot.o

PANPU_RTOS_ALIAS_CTEST  := panpu_rtos_bringup
PANPU_RTOS_TEST_CTEST   := panpu_rtos_bringup_test
PANPU_RTOS_CTEST_OBJECT := panpu_rtos_bringup_entry.o
PANPU_RTOS_CTEST_SRC    := ${GCCDIR}/ctest/SYSTEM/panpu_rtos_bringup_test.c
PANPU_RTOS_LWIP_TEST_CTEST := panpu_rtos_lwip
PANPU_RTOS_LWIP_CTEST_OBJECT := panpu_rtos_lwip_entry.o
PANPU_RTOS_LWIP_CTEST_SRC := ${GCCDIR}/ctest/SYSTEM/panpu_rtos_lwip.c
PANPU_RTOS_LWIP_NETIF_TEST_CTEST := panpu_rtos_lwip_netif_test
PANPU_RTOS_LWIP_NETIF_CTEST_OBJECT := panpu_rtos_lwip_netif_entry.o
PANPU_RTOS_LWIP_NETIF_CTEST_SRC := ${GCCDIR}/ctest/SYSTEM/panpu_rtos_lwip_netif_test.c
PANPU_RTOS_EQOS_ALIAS_CTEST := panpu_rtos_eqos_smoke
PANPU_RTOS_EQOS_TEST_CTEST := panpu_rtos_eqos_smoke_test
PANPU_RTOS_EQOS_CTEST_OBJECT := panpu_rtos_eqos_smoke_entry.o
PANPU_RTOS_EQOS_CTEST_SRC := ${GCCDIR}/ctest/SYSTEM/panpu_rtos_eqos_smoke_test.c
PANPU_RTOS_EQOS_APB_TEST_CTEST := panpu_rtos_eqos_apb_rw_test
PANPU_RTOS_EQOS_APB_CTEST_OBJECT := panpu_rtos_eqos_apb_rw_entry.o
PANPU_RTOS_EQOS_APB_CTEST_SRC := ${GCCDIR}/ctest/SYSTEM/panpu_rtos_eqos_apb_rw_test.c
PANPU_QSPI_COMPAT_DIR   := ${GCCDIR}/ctest/SYSTEM/qspi_rtos_compat
PANPU_QSPI_CTEST_OBJECTS := cdns_qspi_example.o panpu_qspi.o
PANPU_QSPI_INCLUDE_FLAGS := \
	-I ${PANPU_QSPI_COMPAT_DIR} \
	-I ${GCCDIR}/include
PANPU_RTOS_CTEST_DEPS   := \
	${PANPU_RTOS_CTEST_SRC} \
	${GCCDIR}/include/core_cmInstr.h \
	${GCCDIR}/include/cdns_qspi.c \
	${GCCDIR}/include/cdns_qspi.h \
	${GCCDIR}/panpu_rtos/app/main.c \
	${GCCDIR}/panpu_rtos/app/asic_bringup_demo.c \
	${GCCDIR}/panpu_rtos/app/asic_bringup_demo.h \
	${GCCDIR}/panpu_rtos/board/panpu_diag.h \
	${GCCDIR}/panpu_rtos/board/panpu_interrupts.c \
	${GCCDIR}/panpu_rtos/board/panpu_platform.c \
	${GCCDIR}/panpu_rtos/board/panpu_platform.h \
	${GCCDIR}/panpu_rtos/board/panpu_qspi.c \
	${GCCDIR}/panpu_rtos/board/panpu_qspi.h \
	${GCCDIR}/panpu_rtos/config/FreeRTOSConfig.h
PANPU_RTOS_LWIP_CTEST_DEPS := \
	${PANPU_RTOS_LWIP_CTEST_SRC} \
	${GCCDIR}/include/core_cmInstr.h \
	${GCCDIR}/include/cdns_qspi.c \
	${GCCDIR}/include/cdns_qspi.h \
	${GCCDIR}/panpu_rtos/app/main_lwip.c \
	${GCCDIR}/panpu_rtos/app/panpu_lwip_demo.c \
	${GCCDIR}/panpu_rtos/app/panpu_lwip_demo.h \
	${GCCDIR}/panpu_rtos/board/panpu_diag.h \
	${GCCDIR}/panpu_rtos/board/panpu_eth_driver.c \
	${GCCDIR}/panpu_rtos/board/panpu_eth_driver.h \
	${GCCDIR}/panpu_rtos/board/panpu_eth_eqos.c \
	${GCCDIR}/panpu_rtos/board/panpu_eth_eqos.h \
	${GCCDIR}/panpu_rtos/board/panpu_interrupts.c \
	${GCCDIR}/panpu_rtos/board/panpu_platform.c \
	${GCCDIR}/panpu_rtos/board/panpu_platform.h \
	${GCCDIR}/panpu_rtos/board/panpu_qspi.c \
	${GCCDIR}/panpu_rtos/board/panpu_qspi.h \
	${GCCDIR}/panpu_rtos/config/FreeRTOSConfig.h \
	${GCCDIR}/panpu_rtos/config/lwipopts.h \
	${GCCDIR}/panpu_rtos/config/eth_param.h \
	${GCCDIR}/panpu_rtos/port/lwip/eth.h \
	${GCCDIR}/panpu_rtos/port/lwip/ethernetif.c \
	${GCCDIR}/panpu_rtos/port/lwip/sys_arch.c \
	${GCCDIR}/panpu_rtos/port/lwip/sys_arch.h \
	${GCCDIR}/panpu_rtos/third_party/FreeRTOS/list.c \
	${GCCDIR}/panpu_rtos/third_party/FreeRTOS/tasks.c \
	${GCCDIR}/panpu_rtos/third_party/FreeRTOS/queue.c \
	${GCCDIR}/panpu_rtos/third_party/FreeRTOS/portable/GCC/ARM_CM7/r0p1/port.c \
	${GCCDIR}/panpu_rtos/third_party/FreeRTOS/portable/MemMang/heap_4.c \
	$(wildcard ${GCCDIR}/panpu_rtos/third_party/LwIP/api/*.c) \
	$(wildcard ${GCCDIR}/panpu_rtos/third_party/LwIP/core/*.c) \
	$(wildcard ${GCCDIR}/panpu_rtos/third_party/LwIP/core/ipv4/*.c) \
	$(wildcard ${GCCDIR}/panpu_rtos/third_party/LwIP/netif/*.c)
PANPU_RTOS_LWIP_NETIF_CTEST_DEPS := \
	${PANPU_RTOS_LWIP_NETIF_CTEST_SRC} \
	$(filter-out ${PANPU_RTOS_LWIP_CTEST_SRC} ${GCCDIR}/panpu_rtos/app/main_lwip.c ${GCCDIR}/panpu_rtos/app/panpu_lwip_demo.c ${GCCDIR}/panpu_rtos/app/panpu_lwip_demo.h,${PANPU_RTOS_LWIP_CTEST_DEPS})
PANPU_RTOS_EQOS_CTEST_DEPS := \
	${PANPU_RTOS_EQOS_CTEST_SRC} \
	${GCCDIR}/include/sys.h \
	${GCCDIR}/include/uvm_test_lib.h \
	${GCCDIR}/panpu_rtos/board/panpu_diag.h \
	${GCCDIR}/panpu_rtos/board/panpu_eth_driver.c \
	${GCCDIR}/panpu_rtos/board/panpu_eth_driver.h \
	${GCCDIR}/panpu_rtos/board/panpu_eth_eqos.c \
	${GCCDIR}/panpu_rtos/board/panpu_eth_eqos.h
PANPU_RTOS_EQOS_APB_CTEST_DEPS := \
	${PANPU_RTOS_EQOS_APB_CTEST_SRC} \
	${GCCDIR}/include/sys.h \
	${GCCDIR}/include/uvm_test_lib.h
PANPU_RTOS_SYSTICK_OBJECT := panpu_rtos_systick_hal.o
PANPU_RTOS_SYSTICK_SRC    := ${GCCDIR}/include/systick_lib.c
PANPU_RTOS_CTEST_CPUFLAGS := $(CPUFLAGS)
ifeq (${BOOT_MODE}, flash)
PANPU_RTOS_CTEST_CPUFLAGS := -mthumb -mcpu=cortex-m7 -mfpu=vfpv4-d16 -mfloat-abi=hard \
	-Os -ffunction-sections -fdata-sections -fomit-frame-pointer \
	-fno-unroll-loops -fmerge-constants -fno-common
endif
PANPU_RTOS_INCLUDE_FLAGS := \
	-I ${PANPU_QSPI_COMPAT_DIR} \
	-I ${GCCDIR}/include \
	-I ${GCCDIR}/panpu_rtos/app \
	-I ${GCCDIR}/panpu_rtos/board \
	-I ${GCCDIR}/panpu_rtos/config \
	-I ${GCCDIR}/panpu_rtos/npu_rtos/include \
	-I ${GCCDIR}/panpu_rtos/port/lwip \
	-I ${GCCDIR}/panpu_rtos/third_party/FreeRTOS/include \
	-I ${GCCDIR}/panpu_rtos/third_party/FreeRTOS/portable/GCC/ARM_CM7/r0p1 \
	-I ${GCCDIR}/panpu_rtos/third_party/LwIP/include
PANPU_RTOS_EQOS_INCLUDE_FLAGS := \
	-I ${GCCDIR}/include

ifneq ($(filter ${CTEST},${PANPU_RTOS_ALIAS_CTEST} ${PANPU_RTOS_TEST_CTEST}),)
CORE_OBJECT := sys.o uvm_test_lib.o ${PANPU_RTOS_SYSTICK_OBJECT}
CTEST_OBJECT := ${PANPU_RTOS_CTEST_OBJECT}
else ifneq ($(filter ${CTEST},${PANPU_RTOS_EQOS_ALIAS_CTEST} ${PANPU_RTOS_EQOS_TEST_CTEST}),)
CORE_OBJECT := sys.o uvm_test_lib.o
CTEST_OBJECT := ${PANPU_RTOS_EQOS_CTEST_OBJECT}
else ifneq ($(filter ${CTEST},${PANPU_RTOS_EQOS_APB_TEST_CTEST}),)
CORE_OBJECT := sys.o uvm_test_lib.o
CTEST_OBJECT := ${PANPU_RTOS_EQOS_APB_CTEST_OBJECT}
else ifneq ($(filter ${CTEST},${PANPU_RTOS_LWIP_TEST_CTEST}),)
CORE_OBJECT := sys.o uvm_test_lib.o ${PANPU_RTOS_SYSTICK_OBJECT}
CTEST_OBJECT := ${PANPU_RTOS_LWIP_CTEST_OBJECT}
else ifneq ($(filter ${CTEST},${PANPU_RTOS_LWIP_NETIF_TEST_CTEST}),)
CORE_OBJECT := sys.o uvm_test_lib.o ${PANPU_RTOS_SYSTICK_OBJECT}
CTEST_OBJECT := ${PANPU_RTOS_LWIP_NETIF_CTEST_OBJECT}
else
CTEST_OBJECT := ${CTEST}.o
endif


ifeq (${REGRESS}, 1)
svtestname 		:= $(shell awk '/^[a-zA-z]/{print $$1}' ${REGRESS_DIR}/${TESTLIST})
ctestname    	:= $(shell awk '/^[a-zA-z]/{print $$2}' ${REGRESS_DIR}/${TESTLIST})
funcmode    	:= $(shell awk '/^[a-zA-z]/{print $$3}' ${REGRESS_DIR}/${TESTLIST})
defines	    	:= $(shell awk '/^[a-zA-z]/{print $$4}' ${REGRESS_DIR}/${TESTLIST})
bootmode    	:= $(shell awk '/^[a-zA-z]/{print $$5}' ${REGRESS_DIR}/${TESTLIST})
endif

default:
	make leto32_dummy_test CTEST=${CTEST}

regress:
	@echo -e "\e[1;44m${REGRESS_DIR}/${TESTLIST}\e[0m" \
	mkdir -p ${REGRESS_DIR}; \
	echo -e "\e[1;44mstart to submit simulations ...\e[0m"; \
	j=0;\
	svtest_list=(${svtestname}); \
	ctest_list=(${ctestname}); \
	func_list=(${funcmode}); \
	def_list=(${defines}); \
	btm_list=(${bootmode}); \
	for svtest in ${svtestname}; do \
	i=1; \
	ctest=$${ctest_list[$$j]}; \
	func=$${func_list[$$j]}; \
	def=$${def_list[$$j]}; \
	btm=$${btm_list[$$j]}; \
	while [[ $$i -le ${REPEAT_NUM} ]]; do \
	echo -e "\e[1;44mmake $$svtest CTEST=$$ctest SEED=$$RANDOM OUTDIR=${REGRESS_DIR} DUMP=${DUMP} CCOV=1 CM=1 FUNC_MODE=$$func DEFINES=$$def BOOT_MODE=$$btm\e[0m"; \
	make $$svtest CTEST=$$ctest SEED=$$RANDOM OUTDIR=${REGRESS_DIR} DUMP=${DUMP} CCOV=1 CM=1 FUNC_MODE=$$func DEFINES=$$def BOOT_MODE=$$btm; \
	((i=i+1)); \
	((j=j+1)); \
	done; \
	done; \
	svn log -l 1 > ./${REGRESS_DIR}/version.log ; \
	cp ./Makefile ./${REGRESS_DIR}/; \
	cp ./global_tools.mk ./${REGRESS_DIR}/; \
	cp ./demote_report_id ./${REGRESS_DIR}/
	
gen_cov:
	${${EDA}_MERGE}

dve:
	dve -covdir cov.vdb &

#ifeq (${REGRESS}, 1)
#${TESTNAME}: ${${EDA}_DEP} ${REGRESS_DIR} 
#	make build CCOV=1; \
#	iter=1; while[[ $$iter -le ${REPEAT_NUM} ]]; do \
#		make $@ SEED=$$RANDOM REGRESS=0 OUTDIR=${REGRESS_DIR} DUMP=0 CCOV=1; \
#		(( iterr = iter + 1)); \
#	done;
#else

${TESTNAME}: ${OUTDIR} ${COMDIR} ${${EDA}_DEP} ${HEXDIR} ${HEX_FILE} 
	@echo -e "\e[1;44mrun_test=$@ c_test=${CTEST} SEED=${SEED} \e[0m"
ifneq (${CONLY}, 1)
	cd ${HEXDIR};cp -rf ${${EDA}_EXECUTABLE} ./; \
	ln -snf ${HEXDIR} ${SIMDIR}/latest; \
	${${EDA}_EXECUTABLE} ${${EDA}_SIM_OPT} +UVM_TESTNAME=$@ ${TEST_PLUSARGS} -l ${LOGFILE} ${${EDA}_DUMP_ARGS} ${${EDA}_COV_ARGS} ${CMDIR} -cm_name $@_${SEED}_${CTEST};\
	echo "simdir: ${HEXDIR}";
	@cd ${HEXDIR}/; rm -rf ./simv*; rm -rf ./cov.vdb;
else
	@echo  -e "\e[1;43m Skip RUNSIM by CONLY=1 \e[0m"
endif 
	

${HEX_FILE}: ${CORE_OBJECT} ${START_OBJECT} ${CTEST_OBJECT} ${SW_HEXS}
	@echo -e "\e[1;44mPrepare ${CTEST}.${BOOT_MODE}.${FREQ} (.elf,.map,.lst,.bin,.hex) \e[0m"
	cd ${HEXDIR};\
	$(CC) $(CORE_OBJECT) $(START_OBJECT) ${CTEST_OBJECT} $(CPUFLAGS) $(LDFLAGS) -Wl,-Map=${CTEST}.${BOOT_MODE}.map -o ${CTEST}.elf -I ${GCCDIR}/include;\
	$(OBJCOPY) $(CTEST).elf $(CTEST).bin -Obinary;\
	$(OBJCOPY) $(CTEST).elf -Oihex $(CTEST).armhex;\
	$(OBJDUMP) $(CTEST).elf -ClgdS > $(CTEST).lst;\
	$(OBJDUMP) $(CTEST).elf -D > $(CTEST).asm;\
	cp ./$(CTEST).bin in.txt;\
	cp ${GCCDIR}/bin2array ./;\
	chmod +x ./bin2array;\
	./bin2array;\
	cp out.txt ./$(CTEST).${BOOT_MODE}.hex;\
	cp ${GCCDIR}/../sw_bins/*.hex ./; \
	cd ${SIMDIR};

$(filter %.o, ${CTESTNAME}): %.o : %.c
	 @echo  -e "\e[1;44mPrepare $@ \e[0m"
	 $(CC) -c $(CPUFLAGS) $(CFLAGS) $< -o ${HEXDIR}/$@ -I ${GCCDIR}/include 

$(filter %.o, ${PANPU_QSPI_CTEST_OBJECTS}): %.o : %.c
	 @echo  -e "\e[1;44mPrepare $@ \e[0m"
	 $(CC) -c $(CPUFLAGS) $(CFLAGS) $< -o ${HEXDIR}/$@ ${PANPU_QSPI_INCLUDE_FLAGS}

$(filter-out ${PANPU_RTOS_SYSTICK_OBJECT},$(filter %.o, $(CORE_OBJECT))): %.o : %.c
	@echo  -e "\e[1;44mPrepare $@ \e[0m"
	$(CC) -c $(CPUFLAGS) $(CFLAGS) $< -o ${HEXDIR}/$@ -I ${GCCDIR}/include

$(filter %.o, $(START_OBJECT)): %.o : %.s
	@echo  -e "\e[1;44mPrepare $@ \e[0m"
	$(CC) -c $(CPUFLAGS) $(CFLAGS) $< -o ${HEXDIR}/$@ 

#gen sw hex
${HEXDIR}/%.hex: ${GCCDIR}/../sw_bins/%.bin
	@hexdump -v -e '16/1 "%02X "' -e '"\n"' $< | sed 's/ $$//' > $@ 


${${EDA}_DEP}: ${SVFILES} ${GATEFILES} ${DUTFILELIST} 
	@echo  -e "\e[1;44mPrepare ${${EDA}_EXECUTABLE} (eda_dep)\e[0m"
ifneq (${CONLY}, 1)	
ifneq (${NOCMP}, 1)
ifeq (${MIXSIM}, 1)
	@cp ${ANADIR}/* ${COMDIR}/
endif
	cd ${COMDIR}; \
	${${EDA}_COM} -o  ${${EDA}_EXECUTABLE} ${PARTOPTS} ${${EDA}_COM_OPTS} ${DUT_DEFINES} ${DUTFILES} ${TARMACLIBS} ${UVCLIBS} ${UVCDIRS} ${DUT_INC} ${TB_INC} ${TB_DEFINES} ${TB_FILES} ${TEST_DEFINES} -kdb -l compile_${FUNC_MODE}_${DEFINES}_${FREQ}.log  ${${EDA}_COM_COV_ARGS} -cm_dir cov.vdb ${GATESIM_DEF}
else
	@echo  -e "\e[1;43m Skip compile by NOCMP=1 \e[0m"
endif 
else
	@echo  -e "\e[1;43m Skip compile by CONLY=1 \e[0m"
endif

build:  ${OUTDIR} ${COMDIR} 
	@echo  -e "\e[1;44mPrepare ${${EDA}_EXECUTABLE} (build)\e[0m"	
	cd ${COMDIR}; \
	${${EDA}_COM} -o  ${${EDA}_EXECUTABLE} ${${EDA}_COM_OPTS} ${DUT_DEFINES} ${DUTFILES} ${UVCLIBS} ${TARMACLIBS} ${UVCDIRS} ${DUT_INC} ${TB_INC} ${TB_DEFINES} ${TB_FILES} ${TEST_DEFINES} -l compile_${FUNC_MODE}_${DEFINES}_${FREQ}.log ${${EDA}_VERDI_LD_FLAGS} ${${EDA}_COM_COV_ARGS} -cm_dir cov.vdb ${GATESIM_DEF}

${HEXDIR}:
	@echo  -e "\e[1;44mPrepare ${HEXDIR} \e[0m"	
	mkdir -p ${HEXDIR}

${OUTDIR}:
	@echo  -e "\e[1;44mPrepare ${OUTDIR} \e[0m"	
	mkdir -p ${OUTDIR}

${COMDIR}:
	@echo  -e "\e[1;44mPrepare ${COMDIR} \e[0m"
	mkdir -p ${COMDIR}


verdi:
	mkdir -p verdir; cd verdir; \
	${VERDI_HOME}/bin/verdi -ssy -ssv  ${VERDI_TOP} ${DUT_DEFINES} ${DUTFILES} ${DUT_INC} ${TB_FILES}  ${TB_DEFINES} ${TB_INC} ${TEST_DEFINES} +systemverilogext+.sv +systemverilogext+.vp  +systemverilogext+.v ${VERICOM_DUT_DEFINES} -uvmhome ${UVM_HOME} ${UVCLIBS} ${UVCDIRS} -logdir ./ ${GATESIM_DEF} &

verdikdb:
	verdi -simBin ${${EDA}_DEP} -ssf ${WVDIR}/debussy.fsdb -smlog ${WVDIR}/run.log &	


verdiswhw:
	cd ${WVDIR}; \
	hwsw_debug_convert cpuType=Cortex-M7 exeFile=${CTEST}.elf -i tarmac_dbg_drv.log -o hwsw.fsdb; \
	hwsw_debug -ssf hwsw.fsdb -verdi_args "-ssf debussy.fsdb -simBin ${${EDA}_DEP} -smlog ${WVDIR}/run.log" &	\
	cd -;

testlist:
	@echo "TESTNAME = ${TESTNAME}"

clean:
	rm -rf ${COMDIR}

clean_all:
	rm -rf ${COMDIR} ${OUTDIR}  verdi* regress* vc_hdrs* novas*

cleangate:
	rm -rf ${COMDIR}/simv*gate*

cleanrtl:
	rm -rf ${COMDIR}/simv*rtl*

help:
	@echo "goto ltrun"
${PANPU_RTOS_CTEST_OBJECT}: ${PANPU_RTOS_CTEST_DEPS}
	 @echo  -e "\e[1;44mPrepare $@ \e[0m"
	 $(CC) -c $(PANPU_RTOS_CTEST_CPUFLAGS) $(CFLAGS) $< -o ${HEXDIR}/$@ ${PANPU_RTOS_INCLUDE_FLAGS}

${PANPU_RTOS_LWIP_CTEST_OBJECT}: ${PANPU_RTOS_LWIP_CTEST_DEPS}
	 @echo  -e "\e[1;44mPrepare $@ \e[0m"
	 $(CC) -c $(PANPU_RTOS_CTEST_CPUFLAGS) $(CFLAGS) $< -o ${HEXDIR}/$@ ${PANPU_RTOS_INCLUDE_FLAGS}

${PANPU_RTOS_LWIP_NETIF_CTEST_OBJECT}: ${PANPU_RTOS_LWIP_NETIF_CTEST_DEPS}
	 @echo  -e "\e[1;44mPrepare $@ \e[0m"
	 $(CC) -c $(PANPU_RTOS_CTEST_CPUFLAGS) $(CFLAGS) $< -o ${HEXDIR}/$@ ${PANPU_RTOS_INCLUDE_FLAGS}

${PANPU_RTOS_EQOS_CTEST_OBJECT}: ${PANPU_RTOS_EQOS_CTEST_DEPS}
	 @echo  -e "\e[1;44mPrepare $@ \e[0m"
	 $(CC) -c $(PANPU_RTOS_CTEST_CPUFLAGS) $(CFLAGS) $< -o ${HEXDIR}/$@ ${PANPU_RTOS_EQOS_INCLUDE_FLAGS}

${PANPU_RTOS_EQOS_APB_CTEST_OBJECT}: ${PANPU_RTOS_EQOS_APB_CTEST_DEPS}
	 @echo  -e "\e[1;44mPrepare $@ \e[0m"
	 $(CC) -c $(PANPU_RTOS_CTEST_CPUFLAGS) $(CFLAGS) $< -o ${HEXDIR}/$@ ${PANPU_RTOS_EQOS_INCLUDE_FLAGS}

${PANPU_RTOS_SYSTICK_OBJECT}: ${PANPU_RTOS_SYSTICK_SRC}
	 @echo  -e "\e[1;44mPrepare $@ \e[0m"
	 $(CC) -c $(CPUFLAGS) $(CFLAGS) -DSysTick_Handler=panpu_systick_hal_handler $< -o ${HEXDIR}/$@ -I ${GCCDIR}/include
