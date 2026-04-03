`ifndef GMAC_SMOKE_TEST_4
`define GMAC_SMOKE_TEST_4

//gmac3
  // ----------------- Register Offset Definitions -----------------
  // GMAC_DRAM3
//  `define GMAC_DRAM            64'h1_6000_0000

  // DMA Mode Register
  `define DMA_MODE_OFF         32'h0000_1000
  `define DMA_SYSBUS_MODE_OFF  32'h0000_1004
  
  // Channel Control Register Offsets
  `define CH_CONTROL_OFF       32'h0000_1100  // DMA Channel Control
  `define CH_TX_CTRL_OFF       32'h0000_1104  // Transmit Control
  `define CH_RX_CTRL_OFF       32'h0000_1108  // Receive Control
  
  // Descriptor List Address Registers
  `define CH_TX_LIST_HA_OFF    32'h0000_1110  // Transmit High Address (optional)
  `define CH_TX_LIST_LA_OFF    32'h0000_1114  // Transmit Low Address
  `define CH_RX_LIST_HA_OFF    32'h0000_1118  // Receive High Address (optional)
  `define CH_RX_LIST_LA_OFF    32'h0000_111C  // Receive Low Address
  
  // Tail Pointer and Ring Length Registers
  `define CH_TX_TAIL_OFF       32'h0000_1120  // Transmit Tail Pointer
  `define CH_RX_TAIL_OFF       32'h0000_1128  // Receive Tail Pointer
  `define CH_TX_RINGLEN_OFF    32'h0000_112C  // Transmit Ring Length (TDRL)
  `define CH_RX_CTRL2_OFF      32'h0000_1130  // Receive Control 2 (includes RDRL)
  
  // Interrupt Enable Register
  `define CH_INT_EN_OFF        32'h0000_1134  // Interrupt Enable
  
  // Control Bit Definitions
  //localparam int ST_BIT = 0;  // Transmit Control Start bit
  //localparam int SR_BIT = 0;  // Receive Control Start bit

  //MTL Register
  `define MTL_OM_OFS             32'h0000_0C00 // MTL_Operation_Mode
  `define MTL_RXQ_DMA_MAP0_OFS   32'h0000_0C30 // RxQ-DMA map[0]
  `define MTL_RXQ_DMA_MAP1_OFS   32'h0000_0C34 // RxQ-DMA map[1]
  `define MTL_TXQ0_OM_OFS        32'h0000_0D00 // TxQ0 Operation Mode
  `define MTL_Q0_INT_CS_OFS      32'h0000_0D2C // Q0 Interrupt Ctrl/Status
  `define MTL_RXQ0_OM_OFS        32'h0000_0D30 // RxQ0 Operation Mode
  `define MTL_Q_STRIDE           32'h0000_0040


  //MAC Register
  `define MAC_CONFIGURATION         32'h000
  `define MAC_Q0_TX_FLOW_CTRL       32'h070
  `define MAC_RX_FLOW_CTRL          32'h090
  `define MAC_ADDR0_HIGH            32'h300
  `define MAC_ADDR0_LOW             32'h304
  `define MAC_PACKET_FILTER         32'h008


`include "top_base_test.sv"

class gmac_smoke_test_4 extends ethernet_base_test;
 

  `uvm_component_utils (gmac_smoke_test_4)

  function new (string name="gmac_smoke_test_4", uvm_component parent=null);
    super.new (name, parent);
  endfunction: new

  /**Build Phase*/
  virtual function void build_phase(uvm_phase phase);
    `uvm_info ("build_phase", "Entered...",UVM_LOW)
    super.build_phase(phase);
    uvm_config_db#(uvm_object_wrapper)::set(this, "env.sequencer.main_phase", "default_sequence", ethernet_null_virtual_sequence::type_id::get());
    mac_cfg.set_rgmii_default_cfg();
    phy_cfg.set_rgmii_default_cfg();
    uvm_config_db#(cust_svt_ethernet_agent_configuration)::set(this, "env", "mac_cfg", mac_cfg);
    uvm_config_db#(cust_svt_ethernet_agent_configuration)::set(this, "env", "phy_cfg", phy_cfg);
    uvm_config_db#(uvm_object_wrapper)::set(this, "env.vip_ethernet_mac.sequencer.main_phase", "default_sequence", ethernet_directed_sequence::type_id::get());
    `uvm_info("build_phase", "Exiting...", UVM_LOW)
  endfunction: build_phase

  // ----------------- Helper Functions and Bit Definitions -----------------
  // Calculate channel offset
  function automatic int unsigned CH_OFF(int ch);
  // Channel Register Stride and Offsets
    localparam int unsigned CH_STRIDE = 'h0080;  // Address stride per channel
    return CH_STRIDE * ch;
  endfunction

  // DMA Tx/Rx Control bit[0]
  `define DMA_TX_ST_BIT = 0
  `define DMA_RX_SR_BIT = 0

  // Base address and global config
  logic [63:0] EQOS_BASE = 'h4006_0000;
  // input  logic [31:0] dma_mode_cfg,
  
  
  // Channel configuration
  int unsigned num_tx_ch = 1;
  int unsigned num_rx_ch = 1;
  
  // Descriptor ring parameters (per channel)
  int unsigned tx_desc_num   [1] = '{256};  // Write TDRL = N-1
  int unsigned rx_desc_num   [1] = '{256}; // Write to RDRL in Rx_Control2
//  logic [63:0] tx_list_addr  [1] =  ;
//  logic [63:0] rx_list_addr  [1] =  ;
//  input  logic [31:0] tx_list_high  [] 
//  input  logic [31:0] rx_list_high  []
  logic use_hi_addr = 1'b1;
  
  // Control register configs
  logic [31:0] ch_control_cfg[1]  = '{32'h0000_0000};  // DMA_CH Control
  logic [31:0] ch_tx_ctrl_cfg[1]  = '{32'h0000_0000};  // DMA_CH Tx Control
  logic [31:0] ch_rx_ctrl_cfg[1]  = '{32'h0000_0000};  // DMA_CH Rx Control
  logic [31:0] ch_rx_ctrl2_cfg[1] = '{32'h0000_00FF}; // DMA_CH Rx Control2
//  logic [31:0] ch_int_en_mask[1]  = '{32'h0000_7FFF};  // Interrupt Enable


  bit [63:0] reg_val;
  bit [63:0] sysbus_cfg;
  int unsigned max_ch = (num_tx_ch > num_rx_ch) ? num_tx_ch : num_rx_ch;


  /**************************************************************************************/
  /*                                     Descriptor                                     */
  /**************************************************************************************/
    localparam bit [31:0] TDES3_OWN = 32'h8000_0000;  
    localparam bit [31:0] TDES3_FD  = 32'h2000_0000;  
    localparam bit [31:0] TDES3_LD  = 32'h1000_0000;  
//    localparam bit [31:0] TDES3_IOC = 32'h0000_0000;  
    
    localparam bit [31:0] RDES3_OWN = 32'h8000_0000;  
//    localparam bit [31:0] RDES3_IOC = 32'h4000_0000; 
    localparam bit [31:0] RDES3_FD  = 32'h2000_0000;  
    localparam bit [31:0] RDES3_LD  = 32'h1000_0000;  
 
    
    
    localparam int DESC_RING_SIZE = 4;      
    localparam int BUFFER_SIZE    = 60;     
    localparam bit [63:0] DESC_BASE_ADDR = 64'h1_8000_0000; //gmac_dram4

function automatic logic [63:0] endian64_swap32 (input logic [63:0] din);
  logic [31:0] hi, lo;
  hi = din[63:32];
  lo = din[31:0];
  hi = {hi[7:0], hi[15:8], hi[23:16], hi[31:24]};
  lo = {lo[7:0], lo[15:8], lo[23:16], lo[31:24]};
  endian64_swap32 = {lo, hi};
endfunction


    //get_tx_desc_addr
    function bit [63:0] get_tx_desc_addr(int ch, int desc_index);       
        return DESC_BASE_ADDR + (ch * DESC_RING_SIZE * 16) + (desc_index * 16);
    endfunction
    
    function bit [63:0] get_rx_desc_addr(int ch, int desc_index);
        return DESC_BASE_ADDR + 
               (num_tx_ch * DESC_RING_SIZE * 16) +
               (ch * DESC_RING_SIZE * 16) + 
               (desc_index * 16);
    endfunction
    
    //buffer_addr
    function bit [63:0] get_tx_buffer_addr(int ch, int desc_index);
        bit [63:0] buffers_base = DESC_BASE_ADDR + ((num_tx_ch + num_rx_ch) * DESC_RING_SIZE * 16);
        return buffers_base + (ch * DESC_RING_SIZE * 4096) + (desc_index * 4096);
    endfunction
    
    function bit [63:0] get_rx_buffer_addr(int ch, int desc_index);
        bit [63:0] buffers_base = DESC_BASE_ADDR + ((num_tx_ch + num_rx_ch) * DESC_RING_SIZE * 16) + (num_tx_ch * DESC_RING_SIZE * 4096);
        return buffers_base + (ch * DESC_RING_SIZE * 4096) + (desc_index * 4096);
    endfunction

    
    task initialize_descriptor_rings();
        `uvm_info("DESCRIPTOR", "Starting descriptor ring initialization via AXI...", UVM_LOW);
        
        
        for (int ch = 0; ch < num_tx_ch; ch++) begin
            initialize_tx_descriptors_axi(ch);
        end
        
        
        for (int ch = 0; ch < num_rx_ch; ch++) begin
            initialize_rx_descriptors_axi(ch);
        end
        
        `uvm_info("DESCRIPTOR", "Descriptor ring initialization completed", UVM_LOW);
    endtask

//TX
    task initialize_tx_descriptors_axi(int ch);
        bit [63:0] desc_addr;
        bit [63:0] buffer_addr;
        bit [63:0] data = 0;
        int burst_size = 3; 

//new-------------------------------
        int i;
        bit [63:0] word;
        bit [7:0] pkt[0:63];
//new-------------------------------

        
        for (int i = 0; i < DESC_RING_SIZE; i++) begin
            desc_addr = get_tx_desc_addr(ch, i);
            buffer_addr = get_tx_buffer_addr(ch, i);
            
            
            data[31:0] = buffer_addr[31:0];
            data[63:32] = 1'b1;
            panpu_axi_write(6, burst_size, desc_addr, data);

            panpu_axi_read(6, burst_size, desc_addr, data);
            `uvm_info("DESCRIPTOR", $sformatf("TDES1 - TDES0: %0x",data), UVM_LOW);
            //panpu_axi_write(6, burst_size, desc_addr, data);
            //`uvm_info("DESCRIPTOR", $sformatf(": %0x",data), UVM_LOW);          
            
//            data = (1 << 31) | (BUFFER_SIZE & 32'h7FFF); // IOC=1, Buffer Size
            data = 64'h0;
            data[31:0] = data[31:0] | BUFFER_SIZE;

//	    if(i == 0) begin
              data[63:32] = data[63:32] | TDES3_FD;
//            end
            
//	    if(i == DESC_RING_SIZE-1) begin
              data[63:32] = data[63:32] | TDES3_LD;
//            end

            data[63:32] = data[63:32] | TDES3_OWN;
            panpu_axi_write(6, burst_size, desc_addr + 8, data);

            panpu_axi_read(6, burst_size, desc_addr + 8, data);
            `uvm_info("DESCRIPTOR", $sformatf("TDES3 - TDES2: %0x",data), UVM_LOW);            
            
//            data = 32'h0;
//            panpu_axi_write(6, burst_size, desc_addr + 16, data);
            
            
//            data = TDES3_OWN | TDES3_FD | TDES3_LD;
//            panpu_axi_write(6, burst_size, desc_addr + 24, data);

//new-------------------------------
            // dst
            pkt[0]=8'h00; pkt[1]=8'h00; pkt[2]=8'h00; pkt[3]=8'h00; pkt[4]=8'h44; pkt[5]=8'h55;
            pkt[6]=8'h12; pkt[7]=8'h22; 
            // src
            pkt[8]=8'h33; pkt[9]=8'h44; pkt[10]=8'h55; pkt[11]=8'h66;
            // type
            pkt[12]=8'h08; pkt[13]=8'h00;
            // payload
            for (int j=14; j<64; j++) pkt[j] = j[7:0];
            
            for (int k=0; k<64; k+=8) begin
                word = {pkt[k], pkt[k+1], pkt[k+2], pkt[k+3], pkt[k+4], pkt[k+5], pkt[k+6], pkt[k+7]};
                word = endian64_swap32(word);
                panpu_axi_write(6, burst_size, buffer_addr + k, word);
            end
//new-------------------------------            
            
        end
        
        `uvm_info("DESCRIPTOR", $sformatf("TX Channel %0d: %0d descriptors initialized at 0x%016x", 
                 ch, DESC_RING_SIZE, get_tx_desc_addr(ch, 0)), UVM_MEDIUM);

        
    endtask

//RX------------------------

    task initialize_rx_descriptors_axi(int ch);
        bit [63:0] desc_addr;
        bit [63:0] buffer_addr;
        bit [63:0] data;
        int burst_size = 3;
        
//new-------------------------------        
        int i;
        bit [31:0] word;
        bit [7:0] pkt[0:63];
//new------------------------------- 
        
        for (int i = 0; i < DESC_RING_SIZE; i++) begin
            desc_addr = get_rx_desc_addr(ch, i);
            buffer_addr = get_rx_buffer_addr(ch, i);
            
            
            data[31:0] = buffer_addr[31:0];
            data[63:32] = 1'b1;
            panpu_axi_write(6, burst_size, desc_addr, data);

            panpu_axi_read(6, burst_size, desc_addr, data);
            `uvm_info("DESCRIPTOR", $sformatf("RDES1 - RDES0: %0x",data), UVM_LOW);            
            
//            data[63:32] = BUFFER_SIZE & 32'h7FFF;
            data = 64'h0;
            //data[31:0] = data[31:0] | BUFFER_SIZE;
            //data[63:32] = data[63:32] | RDES3_FD;
            //data[63:32] = data[63:32] | RDES3_LD;
            data[63:32] = data[63:32] | RDES3_OWN;
            data[56] = 'b1;
            panpu_axi_write(6, burst_size, desc_addr + 8, data);

            panpu_axi_read(6, burst_size, desc_addr + 8, data);
            `uvm_info("DESCRIPTOR", $sformatf("RDES3 - RDES2: %0x",data), UVM_LOW);
            
            
//            data = 32'h0;
//            panpu_axi_write(6, burst_size, desc_addr + 16, data);
            
            
//            data = RDES3_OWN | RDES3_IOC;
//            panpu_axi_write(6, burst_size, desc_addr + 24, data);

//new-------------------------------
            //// dst
            //pkt[0]=8'hFF; pkt[1]=8'hFF; pkt[2]=8'hFF; pkt[3]=8'hFF; pkt[4]=8'hFF; pkt[5]=8'hFF;
            //// src
            //pkt[6]=8'h00; pkt[7]=8'h11; pkt[8]=8'h22; pkt[9]=8'h33; pkt[10]=8'h44; pkt[11]=8'h55;
            //// type
            //pkt[12]=8'h08; pkt[13]=8'h00;
            //// payload
            //for (int j=14; j<64; j++) pkt[j] = j[7:0];
            //
            //for (int k=0; k<64; k+=8) begin
            //    word = {pkt[k], pkt[k+1], pkt[k+2], pkt[k+3], pkt[k+4], pkt[k+5], pkt[k+6], pkt[k+7]};
            //    panpu_axi_write(6, burst_size, buffer_addr + k, word);
            //end
//new-------------------------------
            

        end
        
        `uvm_info("DESCRIPTOR", $sformatf("RX Channel %0d: %0d descriptors initialized at 0x%016x", 
                 ch, DESC_RING_SIZE, get_rx_desc_addr(ch, 0)), UVM_MEDIUM);
    endtask

  /**************************************************************************************/
  /*                                     main phase                                     */
  /**************************************************************************************/
  virtual task main_phase(uvm_phase phase);
    ethernet_directed_sequence eth_seq;
    `uvm_info("main_phase", "Entered...", UVM_LOW)
    phase.raise_objection(this);
    super.main_phase(phase);
    void'(uvm_hdl_force("hdl_top.u_thinker_lilm.u_nic_system.u_nic_system_up_wrap.u_nic_system_up.u_system_reg.gmac_dram_down1_sel", 1'b1)); // NPU1 -> GMAC_DRAM4~7
    `uvm_info("main_phase", "check cfg1", UVM_LOW)
    mac_cfg.print();
    `uvm_info("main_phase", "check cfg2", UVM_LOW)
    //ethernet_env.vip_ethernet_mac.cfg.print();
    `uvm_info("main_phase", "check cfg1", UVM_LOW)
    `uvm_info("main_phase", "check cfg1", UVM_LOW)


    // --------------------------
    // Step 1: Software Reset
    // --------------------------
    panpu_ahb_read(0, EQOS_BASE + `DMA_MODE_OFF, reg_val);
    reg_val[0] = 1'b1;  
    panpu_ahb_write(0, EQOS_BASE + `DMA_MODE_OFF, reg_val);
    
    panpu_ahb_read(0, EQOS_BASE + `DMA_MODE_OFF, reg_val);
    `uvm_info("DMA", $sformatf("Software Reset : reset = %0x",reg_val), UVM_LOW);
  
    // --------------------------
    // Step 2: Poll Reset Completion
    // --------------------------
    do begin
      panpu_ahb_read(0, EQOS_BASE + `DMA_MODE_OFF, reg_val);
    end while (reg_val[0]);

    panpu_ahb_read(0, EQOS_BASE + `DMA_MODE_OFF, reg_val);
    `uvm_info("DMA", $sformatf("Software Reset finish: reset = %0x",reg_val), UVM_LOW);

  // --------------------------
  // Step 3:the behavior of AXI master
  // --------------------------
  panpu_ahb_read(0, EQOS_BASE + `DMA_SYSBUS_MODE_OFF, reg_val);
  reg_val[12] = 1'b1;         //AAL
  reg_val[0]  = 1'b0;         //FB Fixed burst or undefined burst
  reg_val[11] = 1'b1;         //
//  reg_val[14:12]  = 3'b111;   //Tx PBL: 4, 8, 16 beats enabled
//  reg_val[19:16]  = 4'b1111;  //Rx PBL: 4, 8, 16, 32 beats enabled (if supported)
  panpu_ahb_write(0, EQOS_BASE + `DMA_SYSBUS_MODE_OFF, reg_val);

  panpu_ahb_read(0, EQOS_BASE + `DMA_SYSBUS_MODE_OFF, reg_val);
  `uvm_info("DMA", $sformatf("the behavior of AXI master: reset = %0x",reg_val), UVM_LOW);

  // --------------------------
  // Step 4: Descriptor Ring Setup
  // --------------------------
  initialize_descriptor_rings();
 
  `uvm_info("DMA", $sformatf("DESCRIPTOR set up finish"), UVM_LOW);

  // --------------------------
  // Steps 5-10: Channel Initialization
  // --------------------------
  for (int ch = 0; ch < max_ch; ch++) begin
    int unsigned ch_offset = CH_OFF(ch);
//    int unsigned tx_len_m1 = (tx_desc_num[ch] > 0) ? tx_desc_num[ch]-1 : 0;
    int unsigned tx_len_m1 = (DESC_RING_SIZE > 0) ? DESC_RING_SIZE : 0;
    // Step 5: Program Ring Lengths
    if (ch < num_tx_ch) 
    begin
      panpu_ahb_read(0, EQOS_BASE + ch_offset + `CH_TX_RINGLEN_OFF, reg_val);
      reg_val[9:0] = 'h3ff;
      panpu_ahb_write(0, EQOS_BASE + ch_offset + `CH_TX_RINGLEN_OFF, reg_val);
    end
    
    if (ch < num_rx_ch) 
    begin
      panpu_ahb_read(0, EQOS_BASE + ch_offset + `CH_RX_CTRL2_OFF, reg_val);
//      reg_val = (reg_val & ~32'h3FF) | ((rx_desc_num[ch] > 0 ? (rx_desc_num[ch]-1) : 0) & 32'h3FF);
      reg_val = (reg_val & ~32'h3FF) | ((DESC_RING_SIZE > 0 ? (DESC_RING_SIZE-1) : 0) & 32'h3FF);
      panpu_ahb_write(0, EQOS_BASE + ch_offset + `CH_RX_CTRL2_OFF, reg_val);
    end

  panpu_ahb_read(0, EQOS_BASE + ch_offset + `CH_TX_RINGLEN_OFF, reg_val);
  panpu_ahb_read(0, EQOS_BASE + ch_offset + `CH_RX_CTRL2_OFF, sysbus_cfg);
  `uvm_info("DMA", $sformatf("Ring Lengths: tx = %0x , rx = %0x",reg_val, sysbus_cfg), UVM_LOW);
    // Step 6: Initialize Descriptor Lists
//  for (int i = 0; i < DESC_RING_SIZE; i++) begin
//    bit [63:0] desc_tx_addr;
//    bit [63:0] desc_rx_addr;
//    desc_tx_addr = get_tx_desc_addr(ch, i);
//    desc_rx_addr = get_rx_desc_addr(ch, i);
//    buffer_addr = get_rx_buffer_addr(ch, i);
    if (use_hi_addr) begin
      if (ch < num_tx_ch) begin
        panpu_ahb_read(0, EQOS_BASE + ch_offset + `CH_TX_LIST_HA_OFF, reg_val);
        reg_val = DESC_BASE_ADDR[63:32];
        panpu_ahb_write(0, EQOS_BASE + ch_offset + `CH_TX_LIST_HA_OFF, reg_val);
      end
      if (ch < num_rx_ch) begin
        panpu_ahb_read(0, EQOS_BASE + ch_offset + `CH_RX_LIST_HA_OFF, reg_val);
        reg_val = DESC_BASE_ADDR[63:32];
        panpu_ahb_write(0, EQOS_BASE + ch_offset + `CH_RX_LIST_HA_OFF, reg_val);
      end
    end
    
    if (ch < num_tx_ch) 
    begin
      panpu_ahb_read(0, EQOS_BASE + ch_offset + `CH_TX_LIST_LA_OFF, reg_val);   
      reg_val[31:0] = DESC_BASE_ADDR[31:0] & 32'hffff_ffff;  
      panpu_ahb_write(0, EQOS_BASE + ch_offset + `CH_TX_LIST_LA_OFF, reg_val);

      panpu_ahb_read(0, EQOS_BASE + ch_offset + `CH_TX_TAIL_OFF, reg_val);
      reg_val[31:0] = DESC_BASE_ADDR[31:0] + (tx_len_m1[9:0] *16);
      panpu_ahb_write(0, EQOS_BASE + ch_offset + `CH_TX_TAIL_OFF, reg_val);
    end
    
    if (ch < num_rx_ch) 
    begin
      panpu_ahb_read(0, EQOS_BASE + ch_offset + `CH_RX_LIST_LA_OFF, reg_val);   
      //reg_val[31:0] = (DESC_BASE_ADDR[31:0] & 32'hffff_ffff) + 'h40;  
      reg_val[31:0] = 'h8000_0040;  
      `uvm_info("DMA", $sformatf("rx descb base is = %0x",reg_val), UVM_LOW);
      panpu_ahb_write(0, EQOS_BASE + ch_offset + `CH_RX_LIST_LA_OFF, reg_val);

      panpu_ahb_read(0, EQOS_BASE + ch_offset + `CH_RX_TAIL_OFF, reg_val);
      reg_val[31:0] = DESC_BASE_ADDR[31:0] + (tx_len_m1[9:0] *16) + 'h40;
      panpu_ahb_write(0, EQOS_BASE + ch_offset + `CH_RX_TAIL_OFF, reg_val);
    end


//  panpu_ahb_read(0, EQOS_BASE + ch_offset + `CH_TX_LIST_HA_OFF, reg_val);
    panpu_ahb_read(0, EQOS_BASE + ch_offset + `CH_TX_LIST_LA_OFF, reg_val);
    panpu_ahb_read(0, EQOS_BASE + ch_offset + `CH_TX_TAIL_OFF, sysbus_cfg);
    `uvm_info("DMA", $sformatf("Descriptor Lists TX: address = %0x , tail = %0x",reg_val, sysbus_cfg), UVM_LOW);

//  panpu_ahb_read(0, EQOS_BASE + ch_offset + `CH_RX_LIST_HA_OFF, reg_val);
    panpu_ahb_read(0, EQOS_BASE + ch_offset + `CH_RX_LIST_LA_OFF, reg_val);
    panpu_ahb_read(0, EQOS_BASE + ch_offset + `CH_RX_TAIL_OFF, sysbus_cfg);
    `uvm_info("DMA", $sformatf("Descriptor Lists RX: address = %0x , tail = %0x",reg_val, sysbus_cfg), UVM_LOW);

//  end
    // Step 7: Configure Control Registers
    if (ch < num_tx_ch)
    begin
      panpu_ahb_read(0, EQOS_BASE + ch_offset + `CH_CONTROL_OFF, reg_val);
      reg_val[13:0] = 14'h40;   //MSS: 64
      panpu_ahb_write(0, EQOS_BASE + ch_offset + `CH_CONTROL_OFF, reg_val);

      panpu_ahb_read(0, EQOS_BASE + ch_offset + `CH_TX_CTRL_OFF, reg_val);
      reg_val[21:16] = 6'b000001;  // TxPBL: 8
      panpu_ahb_write(0, EQOS_BASE + ch_offset + `CH_TX_CTRL_OFF, reg_val);
    end

    if (ch < num_rx_ch)
    begin
      panpu_ahb_read(0, EQOS_BASE + ch_offset + `CH_RX_CTRL_OFF, reg_val);
      reg_val[21:16] = 6'b000001;   // RxPBL: 8
      panpu_ahb_write(0, EQOS_BASE + ch_offset + `CH_RX_CTRL_OFF, reg_val);

      panpu_ahb_write(0, EQOS_BASE + ch_offset + `CH_RX_CTRL2_OFF, reg_val);
      reg_val[9:0] = 10'h3ff;  //RDRL  Receive Descriptor Ring Length
      panpu_ahb_read(0, EQOS_BASE + ch_offset + `CH_RX_CTRL2_OFF, reg_val);
    end

    // Step 8: Enable Interrupts
    if (ch < num_tx_ch) panpu_ahb_read(0, EQOS_BASE + ch_offset + `CH_INT_EN_OFF, reg_val);
    reg_val[15:0] = 16'h0000;
    if (ch < num_tx_ch) panpu_ahb_write(0, EQOS_BASE + ch_offset + `CH_INT_EN_OFF, reg_val);

    // Step 9: Start DMA Channels    
    if (ch < num_tx_ch) begin
      panpu_ahb_read(0, EQOS_BASE + ch_offset + `CH_TX_CTRL_OFF, reg_val);
      reg_val[0] = 1'b1;
      panpu_ahb_write(0, EQOS_BASE + ch_offset + `CH_TX_CTRL_OFF, reg_val);
    end

    if (ch < num_rx_ch) begin
      panpu_ahb_read(0, EQOS_BASE + ch_offset + `CH_RX_CTRL_OFF, reg_val);
      reg_val[0] = 1'b1;
      panpu_ahb_write(0, EQOS_BASE + ch_offset + `CH_RX_CTRL_OFF, reg_val);
    end

    panpu_ahb_read(0, EQOS_BASE + ch_offset + `CH_TX_CTRL_OFF, reg_val);
    panpu_ahb_read(0, EQOS_BASE + ch_offset + `CH_RX_CTRL_OFF, sysbus_cfg);
    `uvm_info("DMA", $sformatf("Start DMA Channels: TX = %0x , RX = %0x",reg_val, sysbus_cfg), UVM_LOW);
  end 
  //--------------------MTL----------------------//
  //automatic init_mtl();

  //step 1: MTL_Operation_Mode
  panpu_ahb_read(0, EQOS_BASE + `MTL_OM_OFS, reg_val);
  reg_val[6:5] = 2'b00;
  reg_val[2] = 1'b0;
  panpu_ahb_write(0, EQOS_BASE + `MTL_OM_OFS, reg_val);

  //step 2:MTL_RxQ_DMA_Map0/1

/*
  panpu_ahb_read(0, EQOS_BASE + `MTL_RXQ_DMA_MAP0_OFS, reg_val);
  reg_val = 32'b0;
  panpu_ahb_write(0, EQOS_BASE + `MTL_RXQ_DMA_MAP0_OFS, reg_val);

  panpu_ahb_read(0, EQOS_BASE + `MTL_RXQ_DMA_MAP1_OFS, reg_val);
  reg_val = 32'b0;
  panpu_ahb_write(0, EQOS_BASE + `MTL_RXQ_DMA_MAP1_OFS, reg_val);
*/
  
  //step 3:MTL_TxQ0_Operation_Mode
  panpu_ahb_read(0, EQOS_BASE + `MTL_TXQ0_OM_OFS, reg_val);
  reg_val[31:16] = 16'h000f;    //TQS
  reg_val[3:2] = 2'b10;         //TXQEN
  reg_val[1] = 1'b1;            //TSF
  panpu_ahb_write(0, EQOS_BASE + `MTL_TXQ0_OM_OFS, reg_val);

  //step 4:MTL_RxQ0_Operation_Mode
  panpu_ahb_read(0, EQOS_BASE + `MTL_RXQ0_OM_OFS, reg_val);
  reg_val[31:20] = 12'h00f;    //RQS
  reg_val[5] = 1'b1;           //RSF
  panpu_ahb_write(0, EQOS_BASE + `MTL_RXQ0_OM_OFS, reg_val);

//  automatic eqos_mac_basic_init();
  
  //--------------------MAC----------------------//
  //step 1:Mac adress
  panpu_ahb_read(0, EQOS_BASE + `MAC_ADDR0_HIGH, reg_val);
  reg_val = 32'h12_22;    //
  panpu_ahb_write(0, EQOS_BASE + `MAC_ADDR0_HIGH, reg_val);

  panpu_ahb_read(0, EQOS_BASE + `MAC_ADDR0_LOW, reg_val);
  reg_val = 32'h3344_5566;    //
  panpu_ahb_write(0, EQOS_BASE + `MAC_ADDR0_LOW, reg_val);

  //step 2:MAC_Packet_Filter
  panpu_ahb_read(0, EQOS_BASE + `MAC_PACKET_FILTER, reg_val);
//  reg_val[31] = 1'b1;   //RA
  reg_val[0] = 1'b1;    //PR
  panpu_ahb_write(0, EQOS_BASE + `MAC_PACKET_FILTER, reg_val);
  
  panpu_ahb_read(0, EQOS_BASE + `MAC_CONFIGURATION, reg_val);
//  reg_val[31] = 1'b1;   //RA
  reg_val[0] = 1'b1;    //PR
  reg_val[1] = 1'b1;    //PR
  reg_val[13] = 1'b1;
  //reg_val[15] = 1'b1;
  panpu_ahb_write(0, EQOS_BASE + `MAC_CONFIGURATION, reg_val);

  #300000ns;
  eth_seq = ethernet_directed_sequence::type_id::create("eth_seq");
  eth_seq.start(env.vip_ethernet_mac1.sequencer);
  #80000ns;

  //mdio
  panpu_ahb_read(0, EQOS_BASE + 'h200, reg_val);
  reg_val[3:2] = 'b10;
  reg_val[0] = 1'b1;
  panpu_ahb_write(0, EQOS_BASE + 'h200, reg_val);
  panpu_ahb_read(0, EQOS_BASE + 'h204, reg_val);
  reg_val[31:16] = 'b01;
  reg_val[15:0] = 'h123456;
  panpu_ahb_write(0, EQOS_BASE + 'h204, reg_val);
  #80000ns;
  phase.drop_objection(this);


  endtask: main_phase

endclass

`endif // gmac_smoke_test_4_SV




