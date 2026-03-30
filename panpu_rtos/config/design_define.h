#ifndef _DESIGN_DEFINE_H_
#define _DESIGN_DEFINE_H_

/*
 * Stage-1 ASIC bring-up configuration.
 * Default behaviour:
 *   1. Boot CM7 + FreeRTOS
 *   2. Start a periodic bring-up task that prints heartbeat information
 *   3. Keep lwIP/NPU disabled until the real ASIC addresses and board hooks
 *      are filled in
 */

#ifndef PANPU_ENABLE_BRINGUP_DEMO
#define PANPU_ENABLE_BRINGUP_DEMO 1
#endif

#ifndef PANPU_ENABLE_LWIP_STACK
#define PANPU_ENABLE_LWIP_STACK 0
#endif

#ifndef PANPU_ENABLE_NETWORK_DEMO
#define PANPU_ENABLE_NETWORK_DEMO 0
#endif

#ifndef PANPU_ENABLE_NPU_DEMO
#define PANPU_ENABLE_NPU_DEMO 0
#endif

/*
 * Network demo selection.
 * Keep the old STM32_* aliases so the copied app_ethernet.c can stay unchanged.
 * These options only take effect when:
 *   PANPU_ENABLE_LWIP_STACK == 1
 *   PANPU_ENABLE_NETWORK_DEMO == 1
 */

/* #define PANPU_TCP_CLIENT_NETCONN */
/* #define PANPU_TCP_SERVER_NETCONN */
/* #define PANPU_UDP_NETCONN */
/* #define PANPU_TCP_CLIENT_SOCKET */
/* #define PANPU_TCP_SERVER_SOCKET */
/* #define PANPU_UDP_VC_SOCKET */
/* #define PANPU_UDP_SOCKET */

#if defined(PANPU_TCP_CLIENT_NETCONN)
#define STM32_TCP_CLIENT_NETCONN
#endif

#if defined(PANPU_TCP_SERVER_NETCONN)
#define STM32_TCP_SERVER_NETCONN
#endif

#if defined(PANPU_UDP_NETCONN)
#define STM32_UDP_NETCONN
#endif

#if defined(PANPU_TCP_CLIENT_SOCKET)
#define STM32_TCP_CLIENT_SOCKET
#endif

#if defined(PANPU_TCP_SERVER_SOCKET)
#define STM32_TCP_SERVER_SOCKET
#endif

#if defined(PANPU_UDP_VC_SOCKET)
#define STM32_UDP_VC_SOCKET
#endif

#if defined(PANPU_UDP_SOCKET)
#define STM32_UDP_SOCKET
#endif

#endif
