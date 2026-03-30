#------------------------------------------------------------------------------------
# TOOLs LOCATIONS
export VCS_HOME   := /tools/eda/synopsys/vcs/U-2023.03
#export IES_HOME   := /tools/eda/cadenceXCELIUM/XCELIUM2109
export UVM_HOME   := /tools/eda/synopsys/verdi/U-2023.03/etc/uvm-1.2
export VERDI_HOME := /tools/eda/synopsys/verdi/U-2023.03
export NOVAS_HOME := /tools/eda/synopsys/verdi/U-2023.03


export VERDI_PLI  := +vpi +vcsd -P $(VERDI_HOME)/share/PLI/VCS/LINUX64/novas.tab $(VERDI_HOME)/share/PLI/VCS/LINUX64/pli.a
export LD_LIBRARY_PATH := $(VERDI_HOME)/share/PLI/IUS/LINUX64/boot:$(LD_LIBRARY_PATH)
export DENALI := /tenwaydata05/data05/tools/cadence/VIPCAT11.30.052/tools/denali_64bit
export LD_LIBRARY_PATH := ${DENALI}/lib:${LD_LIBRARY_PATH}
export NOVAS_FSDB_ENV_MAX_GLITCH_NUM 0

PJ      ?=H743
PROCESS ?=smic40nm


UPF   	?=0
PG      ?=0
MIXSIM  ?=0
VBAT    ?=0

DUMP 	?= 1
CCOV    ?= 0
MERGE   ?= 1

ASSERT_DEBUG_ON ?= 0

PWD   := /bin/pwd

#------------------------------------------------------
#DIRECTORIES
TOPDIR			:= $(dir ${shell ${PWD}})

ifeq (${VBAT}, 0)
ANADIR			:= ${TOPDIR}analog/f403_analog
endif
ifeq (${VBAT}, 1)
ANADIR			:= ${TOPDIR}analog/f403_analog_vbat
endif
TBDIR			:= ${TOPDIR}tb
TARMACDIR		:= ${TOPDIR}tarmac
MODELDIR        := ${TOPDIR}../../systems/model/adda_model
UVCDIR			:= ${TOPDIR}uvc
SVDIR  			:= ${TOPDIR}sv
SEQDIR 			:= ${TOPDIR}seq
TESTDIR			:= ${TOPDIR}test
GATEDIR 		:= ${TOPDIR}gate

SIMDIR			:= $(shell pwd)
COMDIR      	:= ${SIMDIR}/com
OUTDIR      	:= ${SIMDIR}/out
GCCOUTDIR   	:= ${SIMDIR}/gccout
GCCDIR      	:= ${TOPDIR}/software/gcc

#------------------------------------------------------
#FILE AND LOG NAMES
VCS_DEP				:= ${COMDIR}/simv.daidir
VCS_EXECUTABLE		:= ${COMDIR}/simv
IES_DEP  			:= ${COMDIR}/INCA_libs
LOGFILE				:= run.log
COMPILELOG      	:= compile.log
VCS_SIM_OPT			:=
IES_SIM_OPT			:=
TESTSUFFIX			?=
SIMTESTDIR      	:= ${SIMDIR}/${TESTNAME}${TESTSUFFIX}
VERICOM_TOPFILE 	:= ${TBDIR}/tb_top.sv

TOPSVFILES			:= $(wildcard ${SVDIR}/*.sv)
GATEFILES			:= $(wildcard ${GATEDIR}/*.*)
GATEFILES			+= $(wildcard ${GATEDIR}/latest_netlist/*.*)											
TESTFILES			:= $(wildcard ${TESTDIR}/*_test.sv)
TESTNAME			:= $(patsubst %.sv, %, $(notdir $(wildcard ${TESTDIR}/*_test.sv)))
TESTNAME			+= $(patsubst %.sv, %, $(notdir $(wildcard ${TESTDIR}/*/*_test.sv)))
INTERFACES			:= $(shell find ${UVCDIR} ! -path '*/.svn/*' -name *_if.sv)
INTERFACES			+= $(shell find ${SVDIR} ! -path '*/.svn/*' -name *_if.sv)
INTERFACES			+= $(shell find ${TBDIR} ! -path '*/.svn/*' -name *_if.sv)
UVMPKGS				+= $(shell find ${UVCDIR} ! -path '*/.svn/*' -name *_pkg.sv)
UVMPKGS				+= $(shell find ${SVDIR} ! -path '*/.svn/*' -name *_pkg.sv)
UVMPKGS				+= $(shell find ${TESTDIR} ! -path '*/.svn/*' -name *_pkg.sv)
UVCLIBS				:= $(foreach n, $(shell ls ${UVCDIR}), -y ${UVCDIR}/$(n))
TARMACLIBS			:= -y ${TARMACDIR}/verilog/
UVCDIRS				:= $(foreach n, $(shell ls ${UVCDIR}), +incdir+${UVCDIR}/$(n))
TESTDIRS			+= $(foreach n, $(shell ls ${TESTDIR}), +incdir+${TESTDIR}/$(n))
TB_INC				:= +incdir+${TBDIR} +incdir+${SVDIR} +incdir+${SEQDIR} +incdir+${TESTDIR} +incdir+${MODELDIR} +incdir+${TARMACDIR}/verilog ${TESTDIRS}
DUT_INC				:= +incdir+${ANADIR}

SVFILES				:= $(shell find ${TOPDIR} ! -path '*/.svn/*' -name *.sv)
SVFILES				+= $(shell find ${TOPDIR} ! -path '*/.svn/*' -name *.svh)
SVFILES				+= $(shell find ${TARMACDIR} ! -path '*/.svn/*' -name *.v)

#DUTFILELIST		    := $(shell find ${TOPDIR}../../nic_system ! -path '*/.svn/*' -name *.v)
#DUTFILELIST		    :=$(shell awk -F 'PANPU_SIM' '/^\$$/{print "${PROJ_HOME}/" $$2}' ${RTLFLIST}) 

IES_VERDI_LD_FLAGS := -loadpli1 debpli:novas_pli_boot
VCS_VERDI_LD_FLAGS := -LDFLAGS -Wl,-rpath,${VERDI_HOME}/share/PLI/VCS/LINUX64
VCS_TIMING_ARGS    := +notimingchecks 
VCS_OK_WARNINGS    := +warn=noTFIPC +warn=noTMR
VCS_64BIT_ARGS     := -full64

ifeq (${MIXSIM}, 1)
	VCS_MIXSIM_COM_OPT := -ad=${ANADIR}/vcsAD.init +define+MIXSIM 
else	
	VCS_MIXSIM_COM_OPT :=
endif

ifeq (${UPF}, 1)

ifeq (${PJ},H743)
	VCS_UPF_COM_OPT := -upf ${TOPDIR}gate/sim_256.upf +define+UPF 
endif
ifeq (${PROCESS}, 110nm)
	VCS_UPF_COM_OPT := -upf ${TOPDIR}gate/sim_32.upf +define+UPF 
endif

ifeq (${SIM_MODE}, gate)
	VCS_UPF_COM_OPT := -upf ${TOPDIR}gate/sim_256_gate.upf +define+UPF  -power=accurate -power_config ${TOPDIR}gate/upf_db.list
endif
ifeq (${SIM_MODE}, rtl)
	VCS_UPF_COM_OPT := -upf ${TOPDIR}gate/sim_256.upf +define+UPF 
endif
else	
	VCS_UPF_COM_OPT :=
endif

ifeq (${CCOV}, 1)
	VCS_COV_ARGS := -cm line+cond+fsm+tgl+path+branch -cm_hier ${SIMDIR}/cm_config_file
	IES_COV_ARGS := coverage A
	VCS_COM_COV_ARGS := -cm line+cond+fsm+tgl+branch -cm_hier ${SIMDIR}/cm_config_file
	IES_COM_COV_ARGS := coverage A
else
	VCS_COV_ARGS :=
	IES_COV_ARGS :=
	VCS_COM_COV_ARGS :=
	IES_COM_COV_ARGS :=
endif

ifeq (${MERGE}, 1)
	VCS_MERGE := urg ${VCS_64BIT_ARGS}  -lca -dir cov.vdb -report UrgReport -hier ${SIMDIR}/cm_config_file
	IES_MERGE := imc -execmd "merge *test*/cov_work/scop/test* -out all -metrics all"
else
	VCS_MERGE :=
	IES_MERGE :=
endif

ifeq (${ASSERT_DEBUG_ON}, 1)
	ASSERT_DEBUG_COM := -assert enable_diag -assert vpiSeqBeginTime -assert vpiSeqFail
	ASSERT_DEBUG_SIM := -assert report=./assert_output -assert finish_maxfail=100000
else
	ASSERT_DEBUG_COM := 
	ASSERT_DEBUG_SIM := 
endif

VCS_COM = ${VCS_HOME}/bin/vcs
PARTOPTS = -partcomp -top topcfg ${TBDIR}/topcfg.v
#PARTOPTS = 

VCS_COM_OPTS = +vcs+lic+wait +v2k -v2k_generate -error=noMPD -lca -sverilog -debug_all -debug_access+nomemcbk -debug_region=cell+encrypt -ntb_opts uvm-1.2 -timescale=1ns/1ps -unit_timescale=1ns/1ps -Mupdate ${VCS_TIMING_ARGS} ${VCS_64BIT_ARGS} -Mdir=${VCS_EXECUTABLE}Csrc +define+EDA_VCS +define+ASSERT_ON -y ${VCS_HOME}/packages/sva +libext+.v +incdir+${VCS_HOME}/packages/sva -assert svaext ${ASSERT_DEBUG_COM} ${VCS_UPF_COM_OPT} ${VCS_MIXSIM_COM_OPT} 
IES_COM_OPTS = -c -sv -64 -access rwc -uvm -uvmhome /tenwaydata01/tools/INCISIVE15.20.043/tools/methodology/UVM/CDNS-1.2 -vtimescale 1ns/1ps -nospecify -notimingcheck -disable sem2009 +define+EDA_IES+UVM_NO_DEPRECATED+UVM_OBJECT_DO_NOT_NEED_CONSTRUCTOR

ifeq (${GATESIM}, 1)
VCS_SIM_OPT = +ntb_random_seed=${SEED} +vcs+flush+log +ieee +defparam +pulse_x/0 +pulse_r/0 +pathpulse +define+verbose_0 +define+verbose_1 +define+verbose_2 +define+verbose_3 +define+nobanner+UVM_OBJECT_DO_NOT_NEED_CONSTRUCTOR +UVM_VERBOSITY=${VERBOSITY} ${DEMOTE_CMD} ${ASSERT_DEBUG_SIM} ${VCS_UPF_COM_OPT} 
else
VCS_SIM_OPT = +ntb_random_seed=${SEED} +vcs+flush+log +ieee +defparam +pulse_x/0 +pulse_r/0 +pathpulse +define+verbose_0 +define+verbose_1 +define+verbose_2 +define+verbose_3 +define+nobanner+UVM_OBJECT_DO_NOT_NEED_CONSTRUCTOR +UVM_VERBOSITY=${VERBOSITY} ${DEMOTE_CMD} ${ASSERT_DEBUG_SIM} +fsdb+max_var_elem=4194304
endif

#arm toolchain
CHEADLIST     = $(wildcard ${GCCDIR}/include/*.*)
CSRCLIST      = $(wildcard ${GCCDIR}/ctest/*_test.c)
CSRCLIST      += $(wildcard ${GCCDIR}/ctest/*/*_test.c)	
VPATHLIST     = $(wildcard ${GCCDIR}/include)
VPATHLIST     += $(wildcard ${GCCDIR}/ctest)
VPATHLIST     += $(wildcard ${GCCDIR}/ctest/*)
VPATH         = $(subst /tenway,: /tenway,${VPATHLIST} )      
CTESTNAME     = $(patsubst %.c, %.o, $(notdir $(wildcard ${GCCDIR}/ctest/*_test.c)))
CTESTNAME     += $(patsubst %.c, %.o, $(notdir $(wildcard ${GCCDIR}/ctest/*/*_test.c)))
CHEXNAME      = $(patsubst %.c, %.hex, $(notdir $(wildcard ${GCCDIR}/ctest/*_test.c)))
CHEXNAME      += $(patsubst %.c, %.hex, $(notdir $(wildcard ${GCCDIR}/ctest/*/*_test.c)))
SW_BINS       = $(wildcard ${GCCDIR}/../sw_bins/*.bin)
SW_HEXS       = $(patsubst ${GCCDIR}/../sw_bins/%.bin,${HEXDIR}/%.hex,${SW_BINS})


On_STR = -O0
																			   
SRAM_NAME ?= SRAM_48K
CC = arm-none-eabi-gcc
OBJCOPY = arm-none-eabi-objcopy
OBJDUMP = arm-none-eabi-objdump

GUI ?= 0
ifeq (${GUI}, 1)
VCS_COM_OPTS += -kdb -lca -debug_access+all+reverse
VCS_SIM_OPT += -gui -debug_access+all+reverse +fsdb+region +delta
endif
