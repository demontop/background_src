
/**
 * Abstract:
 * This file contains the class extended from svt_ethernet_agent_configuration class.
 * Here the user has customized the configuration parameters as per test case requirement.
 * Additionally, the class encapsulates the configuration for the GMII interface
*/


`ifndef GUARD_CUST_SVT_ETHERNET_AGENT_CONFIGURATION_SV
`define GUARD_CUST_SVT_ETHERNET_AGENT_CONFIGURATION_SV

class cust_svt_ethernet_agent_configuration extends svt_ethernet_agent_configuration;

  /** UVM object utility macro */
  `uvm_object_utils_begin(cust_svt_ethernet_agent_configuration)
  `uvm_object_utils_end


  /** Class constructor */
  function new(string name ="cust_svt_ethernet_agent_configuration" );
    super.new(name);
  endfunction

  /** Function to Set the configuration values for GMII */
  function void set_gmii_default_cfg();
    /** Set the Interface Type :: GMII */
    interface_select = ETH_GMII;
  /** Enable functional coverage for Frame Transactions */
    enable_mac_transaction_cov = 1'b1;
    `uvm_info("set_gmii_default_cfg", $sformatf("GMII_INTF_SEL =  %d.", interface_select), UVM_LOW);
  endfunction

  /** Function to Set the configuration values for MII */
  function void set_mii_default_cfg();
    /** Set the Interface Type :: MII 100M 4 BIT*/
    interface_select = ETH_MII_100M_4BIT;
    `uvm_info("set_mii_default_cfg", $sformatf("MII_INTF_SEL =  %d.", interface_select), UVM_LOW);
  endfunction

  /** Function to Set the configuration values for RGMII */
  function void set_rgmii_default_cfg();
    /** Set the Interface Type :: RGMII 1G */
    interface_select = ETH_RGMII;
    `uvm_info("set_rgmii_default_cfg", $sformatf("RGMII_INTF_SEL =  %d.", interface_select), UVM_LOW);
  endfunction

  /** Function to Set the configuration values for SGMII */
  function void set_sgmii_default_cfg();
    /** Set the Interface Type :: SGMII */
    interface_select = ETH_1G_BASEX_1BIT;
    enable_sgmii_mode = 1;
    qsgmii_an_config_reg = 16'h9801;
    `uvm_info("set_rgmii_default_cfg", $sformatf("SGMII_INTF_SEL =  %d.", interface_select), UVM_LOW);
  endfunction

  /** Function to Set the configuration values for XGMII */
  function void set_xgmii_default_cfg();
    /** Set the Interface Type :: XGMII SDR */
    interface_select = ETH_XGMII_SDR;
    `uvm_info("set_xgmii_default_cfg", $sformatf("XGMII_INTF_SEL =  %d.", interface_select), UVM_LOW);
  endfunction

  /** Function to Set the configuration values for XLGMII */
  function void set_xlgmii_default_cfg();
    /** Set the Interface Type :: XLGMII */
     interface_select = ETH_XLGMII;
    `uvm_info("set_xlgmii_default_cfg", $sformatf("XLGMII_INTF_SEL =  %d.", interface_select), UVM_LOW);
  endfunction

  /** Function to Set the configuration values for CGMII 64-bit Interface*/
  function void set_cgmii_default_cfg();
    /** Set the Interface Type :: CGMII */
    interface_select = ETH_CGMII;
    `uvm_info("set_cgmii_default_cfg", $sformatf("CGMII_INTF_SEL =  %d.", interface_select), UVM_LOW);
  endfunction

  /** Function to Set the configuration values for XAUI */
  function void set_xaui_default_cfg();
    /** Set the Interface Type :: XAUI */
    interface_select = ETH_10G_BASEX_1BIT;
    `uvm_info("set_xaui_default_cfg", $sformatf("XAUI_INTF_SEL =  %d.", interface_select), UVM_LOW);
  endfunction

  /** Function to Set the configuration values for CAUI */
  function void set_caui_default_cfg();
    /** Set the Interface Type :: CAUI */
    interface_select = ETH_CAUI;
    `uvm_info("set_caui_default_cfg", $sformatf("CAUI_INTF_SEL =  %d.", interface_select), UVM_LOW);
  endfunction

  /** Function to Set the configuration values for CSBI (20 lane interface) */
  function void set_csbi_default_cfg();
    /** Set the Interface Type :: CSBI */
    interface_select = ETH_CSBI;
    `uvm_info("set_csbi_default_cfg", $sformatf("CSBI_INTF_SEL =  %d.", interface_select), UVM_LOW);
  endfunction

  /** Function to Set the configuration values for KR interface */
  function void set_kr_default_cfg();
    /** Set the Interface Type :: KR */
    interface_select = ETH_XSBI_SERIAL;
    `uvm_info("set_kr_default_cfg", $sformatf("XSBI_INTF_SEL =  %d.", interface_select), UVM_LOW);
  endfunction


endclass
`endif //GUARD_CUST_SVT_ETHERNET_CONFIGURATION_SV
