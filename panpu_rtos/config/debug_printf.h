#ifndef _DEBUG_PRINTF_H_
#define _DEBUG_PRINTF_H_

#include <stdbool.h>
#include <stdint.h>

#ifndef printf
void printf_test(const char *fmt, ...);
#define printf printf_test
#endif

#ifndef PRINT_DEBUG_ENABLE
#define PRINT_DEBUG_ENABLE 1
#endif

#ifndef PRINT_ERR_ENABLE
#define PRINT_ERR_ENABLE 1
#endif

#ifndef PRINT_INFO_ENABLE
#define PRINT_INFO_ENABLE 0
#endif

#if PRINT_DEBUG_ENABLE
#define PRINT_DEBUG(fmt, args...) \
  do {                            \
    printf("\r\n[DEBUG] >> ");    \
    printf(fmt, ##args);          \
  } while (0)
#else
#define PRINT_DEBUG(fmt, args...)
#endif

#if PRINT_ERR_ENABLE
#define PRINT_ERR(fmt, args...) \
  do {                          \
    printf("\r\n[ERR] >> ");    \
    printf(fmt, ##args);        \
  } while (0)
#else
#define PRINT_ERR(fmt, args...)
#endif

#if PRINT_INFO_ENABLE
#define PRINT_INFO(fmt, args...) \
  do {                           \
    printf("\r\n[INFO] >> ");    \
    printf(fmt, ##args);         \
  } while (0)
#else
#define PRINT_INFO(fmt, args...)
#endif

#define AssertCalled(file, line) printf("\nError:%s,%d\r\n", file, line)
#define ASSERT(x)                     \
  do {                               \
    if ((x) == 0) {                  \
      AssertCalled(__FILE__, __LINE__); \
    }                                \
  } while (0)

typedef enum {
  ASSERT_ERR = 0,
  ASSERT_SUCCESS = 1
} Assert_ErrorStatus;

#ifndef TRUE
#define TRUE true
#endif

#ifndef FALSE
#define FALSE false
#endif

#endif /* _DEBUG_PRINTF_H_ */
