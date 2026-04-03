#include "eth.h"

#include "lwip/pbuf.h"
#include "netif/ethernet.h"

#define IFNAME0 'p'
#define IFNAME1 'n'

typedef struct {
  panpu_eth_driver_t driver;
  uint8_t rx_buffer[ETH_RX_BUFFER_SIZE];
  bool hw_ready;
  bool link_up;
} panpu_ethernetif_t;

static panpu_ethernetif_t g_panpu_ethif;
static bool g_panpu_arp_timer_started = false;

static void arp_timer(void *arg) {
  (void)arg;
  etharp_tmr();
  sys_timeout(ARP_TMR_INTERVAL, arp_timer, NULL);
}

static void low_level_init(struct netif *netif) {
  panpu_eth_init_t init_cfg;

  memset(&g_panpu_ethif, 0, sizeof(g_panpu_ethif));
  memset(&init_cfg, 0, sizeof(init_cfg));

  init_cfg.mac[0] = MAC_ADDR0;
  init_cfg.mac[1] = MAC_ADDR1;
  init_cfg.mac[2] = MAC_ADDR2;
  init_cfg.mac[3] = MAC_ADDR3;
  init_cfg.mac[4] = MAC_ADDR4;
  init_cfg.mac[5] = MAC_ADDR5;
  init_cfg.rx_buffer_size = ETH_RX_BUFFER_SIZE;

  netif->hwaddr_len = ETHARP_HWADDR_LEN;
  memcpy(netif->hwaddr, init_cfg.mac, sizeof(init_cfg.mac));
  netif->mtu = NETIF_MTU;
  netif->flags |= NETIF_FLAG_BROADCAST | NETIF_FLAG_ETHARP;

  g_panpu_ethif.hw_ready =
      (panpu_eth_driver_init(&g_panpu_ethif.driver, &init_cfg) == 0);
  if (g_panpu_ethif.hw_ready) {
    if (panpu_eth_driver_start(&g_panpu_ethif.driver) != 0) {
      g_panpu_ethif.hw_ready = false;
    }
  } else {
#if (PANPU_ENABLE_LOG_PRINT != 0U)
    printf("ETH board hooks are not implemented yet, netif stays down.\r\n");
#endif
  }

  if (!g_panpu_arp_timer_started) {
    sys_timeout(ARP_TMR_INTERVAL, arp_timer, NULL);
    g_panpu_arp_timer_started = true;
  }

  sys_thread_new("eth_input", ethernetif_input, netif, NETIF_IN_TASK_STACK_SIZE,
                 NETIF_IN_TASK_PRIORITY);
  ethernet_link_check_state(netif);
}

static err_t low_level_output(struct netif *netif, struct pbuf *p) {
  uint8_t frame[ETH_FRAME_MAX_SIZE];
  panpu_ethernetif_t *ethernetif = (panpu_ethernetif_t *)netif->state;

  if ((ethernetif == NULL) || !ethernetif->hw_ready || (p == NULL) ||
      (p->tot_len == 0U) || (p->tot_len > sizeof(frame))) {
    return ERR_IF;
  }

  pbuf_copy_partial(p, frame, p->tot_len, 0U);
  if (panpu_eth_driver_output(&ethernetif->driver, frame, p->tot_len) != 0) {
    return ERR_IF;
  }

  return ERR_OK;
}

static struct pbuf *low_level_input(struct netif *netif) {
  err_t err;
  struct pbuf *p = NULL;
  size_t frame_length = 0U;
  panpu_ethernetif_t *ethernetif = (panpu_ethernetif_t *)netif->state;

  if ((ethernetif == NULL) || !ethernetif->hw_ready) {
    return NULL;
  }

  err = panpu_eth_driver_input(&ethernetif->driver, ethernetif->rx_buffer,
                               sizeof(ethernetif->rx_buffer), &frame_length);
  if ((err != 0) || (frame_length == 0U)) {
    return NULL;
  }

  p = pbuf_alloc(PBUF_RAW, (u16_t)frame_length, PBUF_POOL);
  if (p == NULL) {
    return NULL;
  }

  if (pbuf_take(p, ethernetif->rx_buffer, frame_length) != ERR_OK) {
    pbuf_free(p);
    return NULL;
  }

  return p;
}

void ethernetif_input(void *arg) {
  struct netif *netif = (struct netif *)arg;
  uint32_t poll_count = 0U;

  for (;;) {
    struct pbuf *p = low_level_input(netif);

    while (p != NULL) {
      if (netif->input(p, netif) != ERR_OK) {
        pbuf_free(p);
      }
      p = low_level_input(netif);
    }

    if ((poll_count++ % 10U) == 0U) {
      ethernet_link_check_state(netif);
    }

    vTaskDelay(pdMS_TO_TICKS(NETIF_POLL_INTERVAL_MS));
  }
}

err_t ethernetif_init(struct netif *netif) {
  if (netif == NULL) {
    return ERR_ARG;
  }

#if LWIP_NETIF_HOSTNAME
  netif->hostname = "panpu";
#endif

  netif->state = &g_panpu_ethif;
  netif->name[0] = IFNAME0;
  netif->name[1] = IFNAME1;
  netif->output = etharp_output;
  netif->linkoutput = low_level_output;

  low_level_init(netif);
  return ERR_OK;
}

void ethernet_link_check_state(struct netif *netif) {
  panpu_eth_link_state_t link_state;
  panpu_ethernetif_t *ethernetif = (panpu_ethernetif_t *)netif->state;
  bool link_up;

  if (ethernetif == NULL) {
    return;
  }

  link_state = panpu_eth_driver_get_link(&ethernetif->driver);
  link_up = (link_state != PANPU_ETH_LINK_DOWN);

  if (link_up && !ethernetif->link_up) {
    netif_set_link_up(netif);
    netif_set_up(netif);
    ethernetif->link_up = true;
#if (PANPU_ENABLE_LOG_PRINT != 0U)
    printf("Ethernet link up: %s\r\n",
           panpu_eth_link_state_name(link_state));
#endif
    return;
  }

  if (!link_up && ethernetif->link_up) {
    netif_set_link_down(netif);
    netif_set_down(netif);
    ethernetif->link_up = false;
#if (PANPU_ENABLE_LOG_PRINT != 0U)
    printf("Ethernet link down.\r\n");
#endif
  }
}
