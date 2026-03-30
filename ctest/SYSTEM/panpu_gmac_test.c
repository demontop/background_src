#include <stdint.h>
#include <stddef.h>
#include "uvm_test_lib.h"

/* ============================================================
 * 32-bit MMIO access
 * ============================================================ */
static inline void mmio_write32(uintptr_t addr, uint32_t val)                                    //32bit write
{
    *(volatile uint32_t *)addr = val;
}

static inline uint32_t mmio_read32(uintptr_t addr)
{
    return *(volatile uint32_t *)addr;
}

/* Write/Read 64-bit via two 32-bit accesses (little-endian layout) */
static inline void mmio_write64_via32(uintptr_t addr, uint64_t val)                             //32bit read
{
    uint32_t lo = (uint32_t)(val & 0xFFFFFFFFu);
    uint32_t hi = (uint32_t)((val >> 32) & 0xFFFFFFFFu);
    mmio_write32(addr + 0, lo);
    mmio_write32(addr + 4, hi);
}

static inline uint64_t mmio_read64_via32(uintptr_t addr)                                         //64bit read 
{
    uint32_t lo = mmio_read32(addr + 0);
    uint32_t hi = mmio_read32(addr + 4);
    return ((uint64_t)hi << 32) | (uint64_t)lo;
}

/* ============================================================
 * Register Offsets (from your SV)
 * ============================================================ */
 //DMA Mode Register
#define DMA_MODE_OFS            0x00001000u
#define DMA_SYSBUS_MODE_OFS     0x00001004u

//Channel Control Register Offsets
#define CH_CONTROL_OFS          0x00001100u         //DMA Channel Control
#define CH_TX_CTRL_OFS          0x00001104u         //Transmit Control
#define CH_RX_CTRL_OFS          0x00001108u         //Receive Control

//Descriptor List Address Registers
#define CH_TX_LIST_HA_OFS       0x00001110u         //Transmit High Address
#define CH_TX_LIST_LA_OFS       0x00001114u         //Transmit Low Address
#define CH_RX_LIST_HA_OFS       0x00001118u         //Receive High Address
#define CH_RX_LIST_LA_OFS       0x0000111Cu         //Receive Low Address

//Tail Pointer and Ring Length Registers
#define CH_TX_TAIL_OFS          0x00001120u         //Transmit Tail Pointer
#define CH_RX_TAIL_OFS          0x00001128u         //Receive Tail Pointer
#define CH_TX_RINGLEN_OFS       0x0000112Cu         //Transmit Ring Length (TDRL)
#define CH_RX_CTRL2_OFS         0x00001130u         //Receive Control 2 (includes RDRL)

//Interrupt Enable Register
#define CH_INT_EN_OFS           0x00001134u         //Interrupt Enable

//MTL Register
#define MTL_OM_OFS              0x00000C00u         //MTL_Operation_Mode
#define MTL_RXQ_DMA_MAP0_OFS    0x00000C30u         //RxQ-DMA map[0]
#define MTL_RXQ_DMA_MAP1_OFS    0x00000C34u         //RxQ-DMA map[1]
#define MTL_TXQ0_OM_OFS         0x00000D00u         //TxQ0 Operation Mode
#define MTL_Q0_INT_CS_OFS       0x00000D2Cu         //Q0 Interrupt Ctrl/Status
#define MTL_RXQ0_OM_OFS         0x00000D30u         //RxQ0 Operation Mode

//MAC Register
#define MAC_CONFIGURATION_OFS   0x00000000u
#define MAC_PACKET_FILTER_OFS   0x00000008u
#define MAC_ADDR0_HIGH_OFS      0x00000300u
#define MAC_ADDR0_LOW_OFS       0x00000304u

/* ============================================================
 * Test Configuration (from your SV)
 * ============================================================ */
enum {
    CH_STRIDE       = 0x80u,
    DESC_BYTES      = 16u,

    NUM_TX_CH       = 1,
    NUM_RX_CH       = 1,

    DESC_RING_SIZE  = 4,     // you used 4
    BUFFER_SIZE     = 60,    // you used 60 (payload length used in desc)
};

/* Base addresses (from your SV) */
static const uintptr_t EQOS_BASE      = (uintptr_t)0x40050000ull;           //base address              //gmac3
static const uint64_t  DESC_BASE_ADDR = 0x0000000180000000ull; /* 0x1_8000_0000 */                      //dram4

/* Whether program list high address regs */
static const int USE_HI_ADDR = 1;                                                                        //remap?

/* Descriptor bits (keep same as SV intent) */
#define TDES3_OWN   0x80000000u
#define TDES3_FD    0x20000000u
#define TDES3_LD    0x10000000u

#define RDES3_OWN   0x80000000u

/* ============================================================
 * Helpers
 * ============================================================ */
static inline uint32_t ch_off(unsigned ch) { return (uint32_t)(CH_STRIDE * ch); }                      //channel offset

static inline uint64_t buffers_base(void)                                                              //buffer base? dram address?
{
    /* base = DESC_BASE + ((TX+RX)*RING*DESC_BYTES) */
    return DESC_BASE_ADDR + (uint64_t)((NUM_TX_CH + NUM_RX_CH) * DESC_RING_SIZE * DESC_BYTES);
}        //1_8000_0000    +             (   1     +     1    ) *        4       *    16   (byte)

static inline uint64_t get_tx_desc_addr(unsigned ch, unsigned idx)                                      //tx descriptor address?
{
    return DESC_BASE_ADDR + (uint64_t)(ch * DESC_RING_SIZE * DESC_BYTES) + (uint64_t)(idx * DESC_BYTES);
}        //1_8000_0000    +           (ch *      4         *      16   ) +           (idx *     16    )   (byte)

static inline uint64_t get_rx_desc_addr(unsigned ch, unsigned idx)
{
    return DESC_BASE_ADDR
        + (uint64_t)(NUM_TX_CH * DESC_RING_SIZE * DESC_BYTES)
        + (uint64_t)(ch * DESC_RING_SIZE * DESC_BYTES)
        + (uint64_t)(idx * DESC_BYTES);
}        //1_8000_000 + ( 1 * 4 * 16 ) + ( ch * 4 * 16) + ( idx * 16 )

static inline uint64_t get_tx_buffer_addr(unsigned ch, unsigned idx)
{
    return buffers_base() + (uint64_t)(ch * DESC_RING_SIZE * 4096u) + (uint64_t)(idx * 4096u);
}          

static inline uint64_t get_rx_buffer_addr(unsigned ch, unsigned idx)
{
    return buffers_base()
        + (uint64_t)(NUM_TX_CH * DESC_RING_SIZE * 4096u)                                                //rx buffer base
        + (uint64_t)(ch * DESC_RING_SIZE * 4096u)
        + (uint64_t)(idx * 4096u);
}

/* Your SV endian64_swap32:
 * - split into hi/lo 32
 * - byte swap each 32
 * - swap hi/lo positions
 */
static inline uint64_t endian64_swap32(uint64_t din)
{
    uint32_t hi = (uint32_t)(din >> 32);
    uint32_t lo = (uint32_t)(din & 0xFFFFFFFFu);

    hi = ((hi & 0x000000FFu) << 24) |
         ((hi & 0x0000FF00u) <<  8) |
         ((hi & 0x00FF0000u) >>  8) |
         ((hi & 0xFF000000u) >> 24);

    lo = ((lo & 0x000000FFu) << 24) |
         ((lo & 0x0000FF00u) <<  8) |
         ((lo & 0x00FF0000u) >>  8) |
         ((lo & 0xFF000000u) >> 24);

    return ((uint64_t)lo << 32) | (uint64_t)hi;
}

/* ============================================================
 * Descriptor Initialization (originally AXI writes)
 * Here we do CPU MMIO writes to descriptor/buffer memory.
 * ============================================================ */
static void init_tx_descriptors(unsigned ch)
{
    for (unsigned i = 0; i < DESC_RING_SIZE; i++) {
        uint64_t desc_addr   = get_tx_desc_addr(ch, i);
        uint64_t buffer_addr = get_tx_buffer_addr(ch, i);

        /* TDES0/1: buffer address (low) + hi=1 (same as your SV) */
        uint64_t d0 = 0;
        d0 |= (uint64_t)((uint32_t)(buffer_addr & 0xFFFFFFFFu)); /* low 32 */
        d0 |= ((uint64_t)0x00000001u << 32);                     /* hi word = 1 */
        mmio_write64_via32((uintptr_t)desc_addr, d0);

        /* TDES2/3: buf size + FD/LD/OWN in upper word */
        uint64_t d1 = 0;
        d1 |= (uint64_t)((uint32_t)BUFFER_SIZE); /* lower 32 bits */
        uint32_t tdes3 = (TDES3_FD | TDES3_LD | TDES3_OWN);
        d1 |= ((uint64_t)tdes3 << 32);
        mmio_write64_via32((uintptr_t)(desc_addr + 8), d1);

        /* Fill a 64B ethernet frame into buffer (same fields as your SV) */
        uint8_t pkt[64];
        pkt[0]=0x00; pkt[1]=0x00; pkt[2]=0x00; pkt[3]=0x00; pkt[4]=0x44; pkt[5]=0x55;
        pkt[6]=0x12; pkt[7]=0x22;
        pkt[8]=0x33; pkt[9]=0x44; pkt[10]=0x55; pkt[11]=0x66;
        pkt[12]=0x08; pkt[13]=0x00;
        for (unsigned j = 14; j < 64; j++) pkt[j] = (uint8_t)j;

        for (unsigned k = 0; k < 64; k += 8) {
            uint64_t word =
                ((uint64_t)pkt[k+0] << 56) |
                ((uint64_t)pkt[k+1] << 48) |
                ((uint64_t)pkt[k+2] << 40) |
                ((uint64_t)pkt[k+3] << 32) |
                ((uint64_t)pkt[k+4] << 24) |
                ((uint64_t)pkt[k+5] << 16) |
                ((uint64_t)pkt[k+6] <<  8) |
                ((uint64_t)pkt[k+7] <<  0);
            word = endian64_swap32(word);
            mmio_write64_via32((uintptr_t)(buffer_addr + k), word);
        }
    }
}

static void init_rx_descriptors(unsigned ch)
{
    for (unsigned i = 0; i < DESC_RING_SIZE; i++) {
        uint64_t desc_addr   = get_rx_desc_addr(ch, i);
        uint64_t buffer_addr = get_rx_buffer_addr(ch, i);

        /* RDES0/1: buffer address low + hi=1 */
        uint64_t d0 = 0;
        d0 |= (uint64_t)((uint32_t)(buffer_addr & 0xFFFFFFFFu));
        d0 |= ((uint64_t)0x00000001u << 32);
        mmio_write64_via32((uintptr_t)desc_addr, d0);

        /* RDES2/3: OWN in upper word + set bit56 like your SV */
        uint64_t d1 = 0;
        uint32_t rdes3 = RDES3_OWN;
        d1 |= ((uint64_t)rdes3 << 32);
        d1 |= (1ull << 56);
        mmio_write64_via32((uintptr_t)(desc_addr + 8), d1);
    }
}

static void initialize_descriptor_rings(void)
{
    for (unsigned ch = 0; ch < NUM_TX_CH; ch++) init_tx_descriptors(ch);
    for (unsigned ch = 0; ch < NUM_RX_CH; ch++) init_rx_descriptors(ch);
}

/* ============================================================
 * EQoS init sequence (SW reset / sysbus / channel / MTL / MAC)
 * ============================================================ */
static void sw_reset(void)
{
    uint32_t v = mmio_read32(0x40051000u );//EQOS_BASE + DMA_MODE_OFS
    printf_test("v value= %d\n",v);
    printf_test("sw reset step1 finish\n");	
    v |= 0x1u;
    printf_test("sw reset step2 finish\n");	
    mmio_write32(EQOS_BASE + DMA_MODE_OFS, v);
    printf_test("sw reset step3 finish\n");	

    /* poll reset bit clears */
    do {
        v = mmio_read32(EQOS_BASE + DMA_MODE_OFS);
        printf_test("v value= %d\n",v);
        printf_test("sw reset step4 finish\n");	
    } while (v & 0x1u);
    printf_test("sw reset step5 finish\n");	
}

static void program_sysbus_mode(void)
{
    uint32_t v = mmio_read32(EQOS_BASE + DMA_SYSBUS_MODE_OFS);
    v |= (1u << 12);  /* AAL */
    v &= ~(1u << 0);  /* FB = 0 */
    v |= (1u << 11);
    mmio_write32(EQOS_BASE + DMA_SYSBUS_MODE_OFS, v);
}

static void setup_channels(void)
{
    unsigned max_ch = (NUM_TX_CH > NUM_RX_CH) ? NUM_TX_CH : NUM_RX_CH;
    uint32_t ring_len_m1 = (DESC_RING_SIZE > 0) ? (uint32_t)(DESC_RING_SIZE - 1) : 0;

    for (unsigned ch = 0; ch < max_ch; ch++) {
        uint32_t cofs = ch_off(ch);

        /* ring length */
        if (ch < NUM_TX_CH) {
            uint32_t v = mmio_read32(EQOS_BASE + cofs + CH_TX_RINGLEN_OFS);
            v = (v & ~0x3FFu) | (ring_len_m1 & 0x3FFu);
            mmio_write32(EQOS_BASE + cofs + CH_TX_RINGLEN_OFS, v);
        }
        if (ch < NUM_RX_CH) {
            uint32_t v = mmio_read32(EQOS_BASE + cofs + CH_RX_CTRL2_OFS);
            v = (v & ~0x3FFu) | (ring_len_m1 & 0x3FFu);
            mmio_write32(EQOS_BASE + cofs + CH_RX_CTRL2_OFS, v);
        }

        /* list high */
        if (USE_HI_ADDR) {
            uint32_t ha = (uint32_t)((DESC_BASE_ADDR >> 32) & 0xFFFFFFFFu);
            if (ch < NUM_TX_CH) mmio_write32(EQOS_BASE + cofs + CH_TX_LIST_HA_OFS, ha);
            if (ch < NUM_RX_CH) mmio_write32(EQOS_BASE + cofs + CH_RX_LIST_HA_OFS, ha);
        }

        /* list low + tail */
        if (ch < NUM_TX_CH) {
            uint64_t tx_base = get_tx_desc_addr(ch, 0);
            uint64_t tx_tail = get_tx_desc_addr(ch, ring_len_m1);
            mmio_write32(EQOS_BASE + cofs + CH_TX_LIST_LA_OFS, (uint32_t)(tx_base & 0xFFFFFFFFu));
            mmio_write32(EQOS_BASE + cofs + CH_TX_TAIL_OFS,    (uint32_t)(tx_tail & 0xFFFFFFFFu));
        }
        if (ch < NUM_RX_CH) {
            uint64_t rx_base = get_rx_desc_addr(ch, 0);
            uint64_t rx_tail = get_rx_desc_addr(ch, ring_len_m1);
            mmio_write32(EQOS_BASE + cofs + CH_RX_LIST_LA_OFS, (uint32_t)(rx_base & 0xFFFFFFFFu));
            mmio_write32(EQOS_BASE + cofs + CH_RX_TAIL_OFS,    (uint32_t)(rx_tail & 0xFFFFFFFFu));
        }

        /* channel ctrl */
        if (ch < NUM_TX_CH) {
            uint32_t v = mmio_read32(EQOS_BASE + cofs + CH_CONTROL_OFS);
            v = (v & ~0x3FFFu) | 0x0040u; /* MSS=64 */
            mmio_write32(EQOS_BASE + cofs + CH_CONTROL_OFS, v);

            v = mmio_read32(EQOS_BASE + cofs + CH_TX_CTRL_OFS);
            v &= ~(0x3Fu << 16);
            v |=  (0x01u << 16);        /* TxPBL=8 (掳麓脛茫脭颅脨麓路篓 0b000001) */
            mmio_write32(EQOS_BASE + cofs + CH_TX_CTRL_OFS, v);
        }
        if (ch < NUM_RX_CH) {
            uint32_t v = mmio_read32(EQOS_BASE + cofs + CH_RX_CTRL_OFS);
            v &= ~(0x3Fu << 16);
            v |=  (0x01u << 16);        /* RxPBL=8 */
            mmio_write32(EQOS_BASE + cofs + CH_RX_CTRL_OFS, v);
        }

        /* disable interrupts */
        if (ch < NUM_TX_CH) mmio_write32(EQOS_BASE + cofs + CH_INT_EN_OFS, 0x00000000u);

        /* start DMA */
        if (ch < NUM_TX_CH) {
            uint32_t v = mmio_read32(EQOS_BASE + cofs + CH_TX_CTRL_OFS);
            v |= 0x1u;
            mmio_write32(EQOS_BASE + cofs + CH_TX_CTRL_OFS, v);
        }
        if (ch < NUM_RX_CH) {
            uint32_t v = mmio_read32(EQOS_BASE + cofs + CH_RX_CTRL_OFS);
            v |= 0x1u;
            mmio_write32(EQOS_BASE + cofs + CH_RX_CTRL_OFS, v);
        }
    }
}

static void init_mtl(void)
{
    uint32_t v;

    v = mmio_read32(EQOS_BASE + MTL_OM_OFS);
    v &= ~(0x3u << 5);   /* [6:5]=00 */
    v &= ~(1u << 2);     /* bit2=0 */
    mmio_write32(EQOS_BASE + MTL_OM_OFS, v);

    v = mmio_read32(EQOS_BASE + MTL_TXQ0_OM_OFS);
    v &= ~0xFFFF0000u;
    v |=  0x000F0000u;   /* TQS */
    v &= ~(0x3u << 2);
    v |=  (0x2u << 2);   /* TXQEN=2'b10 */
    v |=  (1u << 1);     /* TSF */
    mmio_write32(EQOS_BASE + MTL_TXQ0_OM_OFS, v);

    v = mmio_read32(EQOS_BASE + MTL_RXQ0_OM_OFS);
    v &= ~(0xFFFu << 20);
    v |=  (0x00Fu << 20); /* RQS */
    v |=  (1u << 5);      /* RSF */
    mmio_write32(EQOS_BASE + MTL_RXQ0_OM_OFS, v);
}

static void init_mac(void)
{
    /* MAC address */
    mmio_write32(EQOS_BASE + MAC_ADDR0_HIGH_OFS, 0x00001222u);
    mmio_write32(EQOS_BASE + MAC_ADDR0_LOW_OFS,  0x33445566u);

    /* packet filter: PR=1 */
    uint32_t v = mmio_read32(EQOS_BASE + MAC_PACKET_FILTER_OFS);
    v |= 0x1u;
    mmio_write32(EQOS_BASE + MAC_PACKET_FILTER_OFS, v);

    /* configuration: follow your bits */
    v = mmio_read32(EQOS_BASE + MAC_CONFIGURATION_OFS);
    v |= (1u << 0);
    v |= (1u << 1);
    v |= (1u << 13);
    mmio_write32(EQOS_BASE + MAC_CONFIGURATION_OFS, v);
}

/* ============================================================
 * Entry
 * ============================================================ */
void main(void)
{
    u16 err_cnt=0;
    Stm32_Clock_Init(9);
    printf_test("gmac smoke test \n");	
    /* 1) SW reset */
    sw_reset();
    printf_test("gmac smoke test step1 finish\n");	
    /* 2) sysbus cfg */
    program_sysbus_mode();
    printf_test("gmac smoke test step2 finish\n");
    /* 3) init descriptor rings + buffers (was AXI, now CPU writes) */
    initialize_descriptor_rings();
    printf_test("gmac smoke test step3 finish\n");
    /* 4) program ringlen/list/tail/ctrl/start */
    setup_channels();
    printf_test("gmac smoke test step4 finish\n");
    /* 5) MTL init */
    init_mtl();
    printf_test("gmac smoke test step5 finish\n");
    /* 6) MAC init */
    init_mac();
    printf_test("gmac smoke test step6 finish\n");
    /* 7) 脭颅脌麓脛茫脳卯潞贸脢脟脜脺 VIP seq拢卢脮芒脌茂脕么赂酶脛茫碌脛 SW/driver 脠楼麓楼路垄路垄脣脥/脢脮掳眉 */
    /* e.g. poll DMA status / interrupts / descriptor ownership changes */

    if(err_cnt != 0) uvm_error_index(err_cnt);

    uvm_exit_test();
    while(1);
}