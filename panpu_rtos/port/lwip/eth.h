#ifndef _ETH_H_
#define _ETH_H_

#include "../../board/panpu_eth_driver.h"
#include "sys_arch.h"
#include "../../config/debug_printf.h"
#include "../../config/design_define.h"
#include "../../config/eth_param.h"

#include "FreeRTOS.h"
#include "queue.h"
#include "semphr.h"
#include "task.h"

#include "lwip/api.h"
#include "lwip/arch.h"
#include "lwip/init.h"
#include "lwip/netif.h"
#include "lwip/opt.h"
#include "lwip/sio.h"
#include "lwip/sockets.h"
#include "lwip/sys.h"
#include "lwip/tcpip.h"
#include "lwip/timeouts.h"
#include "netif/etharp.h"

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

extern struct netif gnetif;

#ifndef pdMS_TO_TICKS
#define pdMS_TO_TICKS(ms) \
  ((TickType_t)(((uint64_t)(ms) * (uint64_t)configTICK_RATE_HZ) / 1000ULL))
#endif

#define TCP_CLIENT_RX_BUFFER_SIZE 1500
#define TCP_CLIENT_TX_BUFFER_SIZE 200

#define TCP_SERVER_RX_BUFFER_SIZE 1500
#define TCP_SERVER_TX_BUFFER_SIZE 200

#define UDP_RX_BUFFER_SIZE        1500
#define UDP_TX_BUFFER_SIZE        200

#define TCP_CLIENT_RX_RECV_SIZE   1500
#define TCP_SERVER_RX_RECV_SIZE   1500
#define UDP_RX_RECV_SIZE          1500

#define ETH_RX_BUFFER_SIZE        1536U
#define ETH_FRAME_MAX_SIZE        1536U

#define NETIF_MTU                 1500U
#define NETIF_IN_TASK_STACK_SIZE  1024U
#define NETIF_IN_TASK_PRIORITY    4U
#define NETIF_POLL_INTERVAL_MS    20U

enum tcp_client_states {
  TCP_CLIENT_NONE = 0,
  TCP_CLIENT_CONNECTED,
  TCP_CLIENT_CLOSING,
};

struct tcp_client_struct {
  uint8_t state;
  struct tcp_pcb *pcb;
  struct pbuf *p;
};

enum tcp_server_states {
  TCP_SERVER_NONE = 0,
  TCP_SERVER_ACCEPT,
  TCP_SERVER_CLOSING,
};

struct tcp_server_struct {
  uint8_t state;
  struct tcp_pcb *pcb;
  struct pbuf *p;
};

enum udp_normal_states {
  UDP_NORMAL_NONE = 0,
  UDP_NORMAL_CONNECTED,
  UDP_NORMAL_CLOSING,
};

struct udp_normal_struct {
  uint8_t state;
  struct udp_pcb *pcb;
  struct pbuf *p;
};

void Netif_Config(void);
void User_notification(struct netif *netif);

#ifdef STM32_TCP_CLIENT_NETCONN
void tcp_client_loop(void);
void tcp_client_init(void);
#endif

#ifdef STM32_TCP_SERVER_NETCONN
void tcp_server_loop(void);
void tcp_server_init(void);
#endif

#ifdef STM32_UDP_NETCONN
void udp_normal_loop(void);
void udp_normal_init(void);
#endif

#ifdef STM32_TCP_CLIENT_SOCKET
void tcp_client_loop(void);
void tcp_client_init(void);
#endif

#ifdef STM32_TCP_SERVER_SOCKET
void tcp_server_loop(void);
void tcp_server_init(void);
#endif

#ifdef STM32_UDP_VC_SOCKET
void udp_virtual_connect_loop(void);
void udp_virtual_connect_init(void);
#endif

#ifdef STM32_UDP_SOCKET
void udp_normal_loop(void);
void udp_normal_init(void);
#endif

u32_t sys_now(void);
err_t ethernetif_init(struct netif *netif);
void ethernetif_input(void *arg);
void ethernet_link_check_state(struct netif *netif);

#endif /* _ETH_H_ */
