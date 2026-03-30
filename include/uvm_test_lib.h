#ifndef _UVM_TEST_LIB_H_
#define _UVM_TEST_LIB_H_
#include "sys.h"  

#define DISPLAY_SHARE_BASE        0x2000bfff //a non implement register
#define UVM_C_MESSAGE             0x2000bffc //a non implement register


// Global Signal
#define TEST_QUIT         0x00       // "NULL Char detected by test_model"; 
// RISCV Signal 
#define TEST_START        0x80       // "Test start by M3CORE";
#define TEST_FINISH       0x81       // "Test complete by M3CORE";
#define TEST_FAIL         0x82       // "Msg code FAIL by M3CORE";
#define TEST_PASS         0x83       // "Msg code PASS by M3CORE";     
#include <stdint.h>
#include <errno.h>
#include <unistd.h>
#include <sys/types.h>

#include <stddef.h>            // headers for the print functions
#include <stdarg.h>           // support variable length arguments (printf)
#include <string.h>

#include "sys.h"


void putuvm();
void getuvm();
void sim_start();
void sim_pass();
void sim_fail();
void sim_finish();
void printint(const int dec);
void print_float(const float flt);
void print_test(char string_val []);
void printf_test(const char* fmt, ...);
void uvm_test_index(u16 index);
void uvm_error_index(u16 index);
void uvm_exit_test(void);

void read_check(u32 addr, u32 expect, u32 mask);
#endif

