/**
 * @file - cpswif.c
 * lwIP Ethernet interface for CPSW port
 *
 */

/**
 * Copyright (c) 2001-2004 Swedish Institute of Computer Science.
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without modification,
 * are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
 * 3. The name of the author may not be used to endorse or promote products
 *    derived from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE AUTHOR ``AS IS'' AND ANY EXPRESS OR IMPLIED
 * WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT
 * SHALL THE AUTHOR BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT
 * OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING
 * IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY
 * OF SUCH DAMAGE.
 *
 * This file is part of the lwIP TCP/IP stack.
 *
 * Author: Adam Dunkels <adam@sics.se>
 *
 */
#include "bbb_main.h"
#include <stdint.h>

#include "src/include/lwip/opt.h"
#include "src/include/lwip/opt.h"
#include "src/include/lwip/def.h"
#include "src/include/lwip/mem.h"
#include "src/include/lwip/pbuf.h"
#include "src/include/lwip/sys.h"
#include "src/include/lwip/stats.h"
#include "src/include/lwip/snmp.h"
#include "src/include/netif/etharp.h"
#include "src/include/netif/ppp_oe.h"
#include "src/include/lwip/err.h"
#include "ports/cpsw/include/netif/cpswif.h"
#include "ports/cpsw/include/arch/cc.h"
#include "ports/cpsw/include/lwiplib.h"

/* DriverLib Header Files required for this interface driver. */
#include "eth_hwif.h"
#include "mdio.h"
#include "interrupt.h"
#include "phy.h"
#include "phy_min.h" 

/* CPPI RAM size in bytes */
#ifndef SIZE_CPPI_RAM
#define SIZE_CPPI_RAM                            0x2000
#endif
 
#define PORT_1                                   0x0
#define PORT_2                                   0x1
#define PORT_0_MASK                              0x1
#define PORT_1_MASK                              0x2
#define PORT_2_MASK                              0x4
#define HOST_PORT_MASK                           PORT_0_MASK
#define SLAVE_PORT_MASK(slv_port_num)            (1 << slv_port_num)
#define PORT_MASK                                (0x7)
#define INDV_PORT_MASK(slv_port_num)             (1 << slv_port_num)

#define ENTRY_TYPE                               0x30
#define ENTRY_TYPE_IDX                           7
#define ENTRY_FREE                               0

/* MDIO input and output frequencies in Hz */
#define MDIO_FREQ_INPUT                          125000000
#define MDIO_FREQ_OUTPUT                         1000000

#define CPDMA_BUF_DESC_OWNER                     0x20000000
#define CPDMA_BUF_DESC_SOP                       0x80000000
#define CPDMA_BUF_DESC_EOP                       0x40000000
#define CPDMA_BUF_DESC_EOQ                       0x10000000
#define CPDMA_BUF_DESC_FROM_PORT                 0x70000
#define CPDMA_BUF_DESC_FROM_PORT_SHIFT           16
#define CPDMA_BUF_DESC_TO_PORT(port)             ((port << 16) | 0x100000)
#define CPDMA_BD_LEN_MASK                        0xFFFF
#define CPDMA_BD_PKTLEN_MASK                     0xFFFF

#define MAX_TRANSFER_UNIT                        1500
#define PBUF_LEN_MAX                             1520

#define MIN_PKT_LEN                              60

/* Define those to better describe the network interface. */
#define IFNAME0                                  'e'
#define IFNAME1                                  'n'

#define MASK_LOWER_4BITS_BYTE                    (0x0F)
#define MASK UPPER_4BITS_BYTE                    (0xF0)

#define MASK_BROADCAST_ADDR                      (0xFF)
#define MASK_MULTICAST_ADDR                      (0x01)

#define ALE_ENTRY_VLAN                           0x20
#define ALE_ENTRY_VLANUCAST                      0x30
#define ALE_ENTRY_UCAST                          0x10
#define ALE_ENTRY_MCAST                          0xD0
#define ALE_ENTRY_OUI                            (0x80)
#define ALE_ENTRY_ADDR                           (0x10)
#define ALE_ENTRY_VLAN_ADDR                      (0x30)
#define ALE_VLAN_ENTRY_MEMBER_LIST               0
#define ALE_VLAN_ENTRY_FRC_UNTAG_EGR             3
#define ALE_VLAN_ENTRY_MCAST_UNREG               (1)
#define ALE_VLAN_ENTRY_MCAST_REG                 (2)
#define ALE_VLAN_ENTRY_ID                        (3)
#define ALE_VLAN_ID_MASK                         (0x0FFF)
#define ALE_VLAN_ENTRY_ID_BIT0_BIT7              6
#define ALE_VLAN_ENTRY_TYPE_ID_BIT8_BIT11        7
#define ALE_VLAN_ENTRY_TYPE_ID_BIT8_BIT11_ALIGN  (0x08)
#define ALE_VLANUCAST_ENTRY_ID_BIT0_BIT7         6
#define ALE_VLANUCAST_ENTRY_TYPE_ID_BIT8_BIT11   7     
#define ALE_UCAST_ENTRY_TYPE                     7
#define ALE_UCAST_TYPE_MASK                      (0xC0)
#define ALE_UCAST_TYPE_SHIFT                     (6)
#define ALE_UCAST_TYPE_PERSISTANT                (0x00)
#define ALE_UCAST_TYPE_UNTOUCHED                 (0x40)
#define ALE_UCAST_TYPE_OUI                       (0x80)
#define ALE_UCAST_TYPE_TOUCHED                   (0xC0)
#define ALE_UCAST_ENTRY_DLR_PORT_BLK_SEC         8
#define ALE_UCAST_ENTRY_DLR_BLK_SEC_MASK         (0x03)
#define ALE_UCAST_ENTRY_PORT_SHIFT               2
#define ALE_MCAST_ENTRY_TYPE_FWD_STATE           7
#define ALE_MCAST_ENTRY_TYPE_FWD_STATE_SHIFT     (6)
#define ALE_MCAST_ENTRY_PORTMASK_SUP             8
#define ALE_MCAST_ENTRY_SUPER_MASK               (0x02)
#define ALE_MCAST_ENTRY_SUPER_SHIFT              (1)
#define ALE_MCAST_ENTRY_PORT_MASK                (0x1C)
#define ALE_MCAST_ENTRY_PORTMASK_SHIFT           2

#define SELECT_10_HALF                          (1 << 0)
#define SELECT_10_FULL                          (1 << 1)
#define SELECT_100_HALF                         (1 << 2)
#define SELECT_100_FULL                         (1 << 3)
#define SELECT_1000_HALF                        (1 << 4)
#define SELECT_1000_FULL                        (1 << 5)

#define SELECT_SPEED_10                         (0)
#define SELECT_SPEED_100                        (1)
#define SELECT_SPEED_1000                       (2)

#define SELECT_FORCED                           (0)
#define SELECT_AUTONEG                          (1)
#define SELECT_BOTH                             (2)

#define SELECT_HALF_DUPLEX                      (0)
#define SELECT_FULL_DUPLEX                      (1)

#define CPSW_DEBUG                               0  // debug printing for this file

/* TX Buffer descriptor data structure */
struct cpdma_tx_bd {
  volatile struct cpdma_tx_bd *next;
  volatile u32_t bufptr;
  volatile u32_t bufoff_len;
  volatile u32_t flags_pktlen;
  
  /* helper to know which pbuf this tx bd corresponds to */
  volatile struct pbuf *pbuf;
}cpdma_tx_bd;

/* RX Buffer descriptor data structure */
struct cpdma_rx_bd {
  volatile struct cpdma_rx_bd *next;
  volatile u32_t bufptr;
  volatile u32_t bufoff_len;
  volatile u32_t flags_pktlen;

  /* helper to know which pbuf this rx bd corresponds to */
  volatile struct pbuf *pbuf;
}cpdma_rx_bd;

/**
 * Helper struct to hold the data used to operate on the receive 
 * buffer descriptor ring
 */
struct rxch {
  /* The head of the bd chain which can be allocated for reception*/
  volatile struct cpdma_rx_bd *free_head;

  /* The head of the bd chain which is receiving data */
  volatile struct cpdma_rx_bd *recv_head;

  /* The tail of the bd chain which is receiving data */
  volatile struct cpdma_rx_bd *recv_tail;

  /* The number of free bd's, which can be allocated for reception */
  volatile u32_t free_num;
}rxch;

/**
 * Helper struct to hold the data used to operate on the transmit 
 * buffer descriptor ring 
 */
struct txch {
  /* The bd which is free to send */
  volatile struct cpdma_tx_bd *free_head;
  
  /* The head of the bd chain, being sent */
  volatile struct cpdma_tx_bd *send_head;

  /* The tail of the bd chain, being sent */
  volatile struct cpdma_tx_bd *send_tail;

  /* The number of free bd's, which can be sent */
  volatile u32_t free_num;
}txch;

volatile struct cpdma_tx_bd *free_head;

/**
 * Slave port information
 */
struct cpswport{ 
  u32_t port_base;
  u32_t sliver_base;
  u32_t phy_addr;
  
  /* The PHY is capable of GitaBit or Not */
  u32_t phy_gbps;
}cpswport;

/** 
 * CPSW instance information 
 */
struct cpswinst{
  /* Base addresses */
  u32_t ss_base;
  u32_t mdio_base;
  u32_t wrpr_base;
  u32_t ale_base;
  u32_t cpdma_base;
  u32_t cppi_ram_base;
  u32_t host_port_base;

  /* Slave port information */ 
  struct cpswport port[MAX_SLAVEPORT_PER_INST];

  /* The tx/rx channels for the interface */
  struct txch txch;
  struct rxch rxch;
}cpswinst;

/* Defining set of CPSW base addresses for all the instances */
static struct cpswinst cpsw_inst_data[MAX_CPSW_INST];

/* Minimal polling port: counters are read by the main loop. */
volatile uint32_t net_rx_frames, net_tx_frames, net_drops, net_tx_busy;
static u8_t minimal_tx_buffer[1536] __attribute__((aligned(4)));
static u32_t minimal_tx_active;
static u8_t minimal_rx_buffer[1536] __attribute__((aligned(4)));
void eth0_tx_isr(void);
extern volatile uint32_t net_stage;


/**
* Function to setup the instance parameters inside the interface
* @param  cpswif  The interface structure pointer
* @return None. 
*/
static void 
cpswif_inst_config(struct cpswportif *cpswif) {
  u32_t inst_num = cpswif->inst_num;
  struct cpswinst *cpswinst = &cpsw_inst_data[inst_num];

  /**
   * Code is added for only instance 0. If more instances
   * are there, assign base addresses and phy info here
   */
  if(0 == inst_num) {
    cpswinst->ss_base = CPSW0_SS_REGS;
    cpswinst->mdio_base = CPSW0_MDIO_REGS;
    cpswinst->wrpr_base = CPSW0_WR_REGS;
    cpswinst->cpdma_base = CPSW0_CPDMA_REGS;
    cpswinst->ale_base = CPSW0_ALE_REGS;
    cpswinst->cppi_ram_base = CPSW0_CPPI_RAM_REGS;
    cpswinst->host_port_base = CPSW0_PORT_0_REGS;
    cpswinst->port[PORT_1].port_base = CPSW0_PORT_1_REGS;
    cpswinst->port[PORT_1].sliver_base = CPSW0_SLIVER_1_REGS;
#ifdef CPSW0_PORT_1_PHY_ADDR
    cpswinst->port[PORT_1].phy_addr = CPSW0_PORT_1_PHY_ADDR;
    cpswinst->port[PORT_1].phy_gbps = CPSW0_PORT_1_PHY_GIGABIT;
#endif
    cpswinst->port[PORT_2].port_base = CPSW0_PORT_2_REGS;
    cpswinst->port[PORT_2].sliver_base = CPSW0_SLIVER_2_REGS;
#ifdef CPSW0_PORT_2_PHY_ADDR
    cpswinst->port[PORT_2].phy_addr = CPSW0_PORT_2_PHY_ADDR;
    cpswinst->port[PORT_2].phy_gbps = CPSW0_PORT_2_PHY_GIGABIT;
#endif
  }
}

/**
 * Gives the index of the ALE entry which is free
 * @param  cpswinst  The CPSW instance structure pointer
 *
 * @return index of the ALE entry which is free
 *         ERR_VAL if entry not found
 */
static err_t
cpswif_ale_entry_match_free(struct cpswinst *cpswinst) {
  u32_t ale_entry[ALE_ENTRY_NUM_WORDS];
  s32_t idx;

  /* Check which ALE entry is free starting from 0th entry */
  for (idx = 0; idx < MAX_ALE_ENTRIES; idx++) {
    CPSWALETableEntryGet(cpswinst->ale_base, idx, ale_entry);

    /* Break if the table entry is free */
    if (((*(((u8_t *)ale_entry) + ENTRY_TYPE_IDX))
         & ENTRY_TYPE) == ENTRY_FREE) {
       return idx;
    }
  }

  return ERR_VAL;
}

#ifdef CPSW_DUAL_MAC_MODE
/**
 * Sets the VLAN and VLAN/UCAST entries in ALE table for Dual Mac mode
 * @param cpswinst   The CPSW instance structure pointer
 * @param port_num   The slave port number
 * @param eth_addr   Ethernet address
 *
 * @return None
 */
static void
cpswif_port_to_host_vlan_cfg(struct cpswinst *cpswinst, u32_t port_num,
                             u8_t *eth_addr)
{
  s32_t idx;
  u32_t cnt;
  u32_t ale_v_entry[ALE_ENTRY_NUM_WORDS] = {0, 0, 0};
  u32_t ale_vu_entry[ALE_ENTRY_NUM_WORDS] = {0, 0, 0};

  idx = cpswif_ale_entry_match_free(cpswinst);

  if(MAX_ALE_ENTRIES == idx) {
    return;
  }

  /* Set up the VLAN Entry */
  *(((u8_t *)ale_v_entry) + ALE_VLAN_ENTRY_MEMBER_LIST) = 
                                   HOST_PORT_MASK | SLAVE_PORT_MASK(port_num); 

  /**
   * Set the bit fields for entry type and VLAN ID. Set the port
   * number as VLAN ID. So only lsb 2 bits of VLAN_ID field will be used.
   */
  *(((u8_t *)ale_v_entry) + ALE_VLAN_ENTRY_ID_BIT0_BIT7) = port_num;
  *(((u8_t *)ale_v_entry) + ALE_VLAN_ENTRY_TYPE_ID_BIT8_BIT11) = ALE_ENTRY_VLAN;

  *(((u8_t *)ale_v_entry) + ALE_VLAN_ENTRY_FRC_UNTAG_EGR) = 
                                   HOST_PORT_MASK | SLAVE_PORT_MASK(port_num); 
 
  /* Set the VLAN entry in the ALE table */ 
  CPSWALETableEntrySet(cpswinst->ale_base, idx, ale_v_entry);

  idx = cpswif_ale_entry_match_free(cpswinst);

  if(MAX_ALE_ENTRIES == idx) {
    return;
  }

  /* Set up the VLAN/Unicast Entry */
  for(cnt = 0; cnt < ETHARP_HWADDR_LEN; cnt++) {
    *(((u8_t *)ale_vu_entry) + cnt) = eth_addr[ETHARP_HWADDR_LEN - cnt -1];
  }

  *(((u8_t *)ale_vu_entry) + ALE_VLANUCAST_ENTRY_TYPE_ID_BIT8_BIT11) = 
                                                           ALE_ENTRY_VLANUCAST;
  *(((u8_t *)ale_vu_entry) + ALE_VLANUCAST_ENTRY_ID_BIT0_BIT7) = port_num;

  /* Set the VLAN/Unicast entry in the ALE table */
  CPSWALETableEntrySet(cpswinst->ale_base, idx, ale_vu_entry);
}

#else /* CPSW_DUAL_MAC_MODE */

/**
 * Sets a unicast entry in the ALE table.
 * @param cpswinst   The CPSW instance structure pointer
 * @param port_num   The slave port number
 * @param eth_addr   Ethernet address
 *
 * @return None
 */
static void
cpswif_ale_unicastentry_set(struct cpswinst *cpswinst, u32_t port_num,
                            u8_t *eth_addr) {
  volatile u32_t cnt;
  volatile s32_t idx;
  u32_t ale_entry[ALE_ENTRY_NUM_WORDS] = {0, 0, 0};

  for(cnt = 0; cnt < ETHARP_HWADDR_LEN; cnt++) {
    *(((u8_t *)ale_entry) + cnt) = eth_addr[ETHARP_HWADDR_LEN - cnt -1];
  }

  *(((u8_t *)ale_entry) + ALE_UCAST_ENTRY_TYPE) = ALE_ENTRY_UCAST;
  *(((u8_t *)ale_entry) + ALE_UCAST_ENTRY_DLR_PORT_BLK_SEC) =
                                   (port_num << ALE_UCAST_ENTRY_PORT_SHIFT);

  idx = cpswif_ale_entry_match_free(cpswinst);

  if (idx < MAX_ALE_ENTRIES ) {
    CPSWALETableEntrySet(cpswinst->ale_base, idx, ale_entry);
  }
}

/**
 * Sets a multicast entry in the ALE table
 * @param cpswinst   The CPSW instance structure pointer
 * @param portmask   The port mask for the port number
 * @param eth_addr   Ethernet Address
 *
 * @return index of the ALE entry added
 *         ERR_VAL if table entry is not free
 */
static void
cpswif_ale_multicastentry_set(struct cpswinst *cpswinst, u32_t portmask,
                              u8_t *eth_addr)
{
  volatile u32_t cnt;
  volatile s32_t idx;
  u32_t ale_entry[ALE_ENTRY_NUM_WORDS] = {0, 0, 0};

  idx = cpswif_ale_entry_match_free(cpswinst);
  if (idx < MAX_ALE_ENTRIES ) {
    for (cnt = 0; cnt < ETHARP_HWADDR_LEN; cnt++) {
      *(((u8_t *)ale_entry) + cnt) = eth_addr[ETHARP_HWADDR_LEN - cnt -1];
    }

    *(((u8_t *)ale_entry) + ALE_MCAST_ENTRY_TYPE_FWD_STATE) = ALE_ENTRY_MCAST;
    *(((u8_t *)ale_entry) + ALE_MCAST_ENTRY_PORTMASK_SUP) |=
                                (portmask << ALE_MCAST_ENTRY_PORTMASK_SHIFT);

    CPSWALETableEntrySet(cpswinst->ale_base, idx, ale_entry);
  }
}
#endif /* CPSW_DUAL_MAC_MODE */

#ifdef CPSW_SWITCH_CONFIG
/**
 * Checks the address is value for given type
 *
 * @param   eth_addr   Ethernet Address
 * @param   addr_type  Type of address (Unicast, Multicast, Broadcast)
 *
 * @return  the status
 */
static u32_t
check_valid_addr(u8_t *eth_addr, u32_t addr_type) {
  u32_t cnt = 0;

  if (!addr_type)
    return TRUE;

  for (cnt = 0; cnt < LEN_MAC_ADDRESS; cnt++)
    if ((eth_addr[cnt] & MASK_BROADCAST_ADDR) != MASK_BROADCAST_ADDR)
      break;

  if ((cnt == LEN_MAC_ADDRESS) && (addr_type == ADDR_TYPE_BROADCAST))
    return TRUE;
  else if (cnt == LEN_MAC_ADDRESS)
    return FALSE;
  else if (addr_type == ADDR_TYPE_BROADCAST)
    return FALSE;

  if (addr_type == ADDR_TYPE_MULTICAST) {
    if ((eth_addr[0] & MASK_MULTICAST_ADDR) == MASK_MULTICAST_ADDR)
      return TRUE;
  } else if (addr_type == ADDR_TYPE_UNICAST) {
    if ((eth_addr[0] & MASK_MULTICAST_ADDR) != MASK_MULTICAST_ADDR)
      return TRUE;
  }

  return FALSE;
}

/**
 * Gives the index of the ALE entry which is untouched ageable
 * @param  cpswinst  The CPSW instance structure pointer
 *
 * @return index of the ALE entry which is free
 *         ERR_VAL if entry not found
 */
static err_t
cpswif_ale_entry_match_ageable(struct cpswinst *cpswinst) {
  u32_t ale_entry[ALE_ENTRY_NUM_WORDS];
  u32_t type;
  s32_t idx;

  /* Check which ALE entry is free starting from 0th entry */
  for (idx = 0; idx < MAX_ALE_ENTRIES; idx++) {
    CPSWALETableEntryGet(cpswinst->ale_base, idx, ale_entry);

    type = *(((u8_t *)ale_entry) + ENTRY_TYPE_IDX) & ENTRY_TYPE;

    /* Goto next entry if the ale entry is not valid address */
    if ((type != ALE_ENTRY_ADDR) && (type != ALE_ENTRY_VLAN_ADDR))
      continue;

    if (check_valid_addr((u8_t *)ale_entry, ADDR_TYPE_MULTICAST))
      continue;

    type = *(((u8_t *)ale_entry) + ALE_UCAST_ENTRY_TYPE) & ALE_UCAST_TYPE_MASK;

    if ((type != ALE_UCAST_TYPE_PERSISTANT) && (type != ALE_UCAST_TYPE_OUI))
       return idx;
    }

  return ERR_VAL;
}

/**
 * Configure the rate limit for packets transmit of ports
 * @param  cpswinst    The CPSW instance
 * @param  enable      Enable Rate Limit
 * @param  direction   Select TX or RX mode
 * @param  port_num    Port Number
 * @param  addr_type   Type of Address (Broadcast or Multicast)
 * @param  limit       Vale of rate limit to be set
 *
 * @return  None
 *
 **/
static void
cpswif_rate_limit(struct cpswinst *cpswinst, u32_t enable, u32_t direction,
                  u32_t port_num, u32_t addr_type, u32_t limit) {
  if (!enable) {
    CPSWALERateLimitDisable(cpswinst->ale_base);
  }

  if (addr_type == ADDR_TYPE_BROADCAST) {
    CPSWALEBroadcastRateLimitSet(cpswinst->ale_base, port_num, limit);
  } else if (addr_type == ADDR_TYPE_MULTICAST) {
    CPSWALEMulticastRateLimitSet(cpswinst->ale_base, port_num, limit);
  }

  if (port_num == 0) {
    if (direction) {
      CPSWALERateLimitTXMode(cpswinst->ale_base);
    } else {
      CPSWALERateLimitRXMode(cpswinst->ale_base);
    }
  } else {
    if (direction) {
      CPSWALERateLimitRXMode(cpswinst->ale_base);
    } else {
      CPSWALERateLimitTXMode(cpswinst->ale_base);
    }
  }

  CPSWALERateLimitEnable(cpswinst->ale_base);
}

/**
 * Gives the index of the ALE entry which match address of VLAN
 * @param  cpswinst  The CPSW instance structure pointer
 * @param  eth_addr  Ethernet address
 * @param  vid       VLAN ID
 *
 * @return index of the ALE entry which match address of VLAN
 *         ERR_VAL if entry not found
 */
static err_t
cpswif_ale_entry_match_addr(struct cpswinst *cpswinst, u8_t *eth_addr,
                            u32_t vid) {
  u32_t ale_entry[ALE_ENTRY_NUM_WORDS];
  u32_t type, cnt;
  s32_t idx;

  /* Check which ALE entry is free starting from 0th entry */
  for (idx = 0; idx < MAX_ALE_ENTRIES; idx++) {
    CPSWALETableEntryGet(cpswinst->ale_base, idx, ale_entry);

    type = *(((u8_t *)ale_entry) + ENTRY_TYPE_IDX) & ENTRY_TYPE;

    /* Goto next entry if the ale entry is not valid address */
    if ((type != ALE_ENTRY_ADDR) && (type != ALE_ENTRY_VLAN_ADDR))
      continue;

    if ((*(((u16_t *)ale_entry) + ALE_VLAN_ENTRY_ID) & ALE_VLAN_ID_MASK) != vid)
      continue;

    for (cnt = 0; cnt < ETHARP_HWADDR_LEN; cnt++) {
      if (*(((u8_t *)ale_entry) + cnt) != eth_addr[ETHARP_HWADDR_LEN - cnt -1])
        break;

      if (ETHARP_HWADDR_LEN == (cnt + 1))
        return idx;
    }
  }

  return ERR_VAL;
}

/**
 * Gives the index of the ALE entry which match vlan
 * @param  cpswinst  The CPSW instance structure pointer
 * @param  vid  VLAN ID
 *
 * @return index of the ALE entry which match vlan
 *         ERR_VAL if entry not found
 */
static err_t
cpswif_ale_entry_match_vlan(struct cpswinst *cpswinst, u32_t vid) {
  u32_t ale_entry[ALE_ENTRY_NUM_WORDS];
  u32_t type;
  s32_t idx;

  /* Check which ALE entry is free starting from 0th entry */
  for (idx = 0; idx < MAX_ALE_ENTRIES; idx++) {
    CPSWALETableEntryGet(cpswinst->ale_base, idx, ale_entry);

    type = *(((u8_t *)ale_entry) + ENTRY_TYPE_IDX) & ENTRY_TYPE;

    /* Goto next entry if the ale entry is not valid vlan */
    if (type != ALE_ENTRY_VLAN)
      continue;

    if ((*(((u16_t *)ale_entry) + ALE_VLAN_ENTRY_ID) & ALE_VLAN_ID_MASK) == vid)
      return idx;
  }

  return ERR_VAL;
}

/**
 * Adds an unicast entry in the ALE table.
 * @param cpswinst   The CPSW instance structure pointer
 * @param port_num   The slave port number
 * @param eth_addr   Ethernet address
 * @param flags      Flags Settings
 *                   0x1 - Secure
 *                   0x2 - Block
 *
 * @return index of the ALE entry added
 *         ERR_VAL if table entry is not free
 */
static err_t
cpswif_ale_unicastentry_add(struct cpswinst *cpswinst, u32_t port_num,
                            u8_t *eth_addr, u32_t flags, u32_t ucast_type) {
  volatile u32_t cnt;
  volatile s32_t idx;
  u32_t ale_entry[ALE_ENTRY_NUM_WORDS] = {0, 0, 0};

  idx = cpswif_ale_entry_match_addr(cpswinst, eth_addr, 0);

  if (ERR_VAL == idx)
    idx = cpswif_ale_entry_match_free(cpswinst);

  if (ERR_VAL == idx)
    idx = cpswif_ale_entry_match_ageable(cpswinst);

  if (ERR_VAL == idx)
    return ERR_VAL;

  for(cnt = 0; cnt < ETHARP_HWADDR_LEN; cnt++) {
    *(((u8_t *)ale_entry) + cnt) = eth_addr[ETHARP_HWADDR_LEN - cnt -1];
  }

  *(((u8_t *)ale_entry) + ALE_UCAST_ENTRY_TYPE) = ALE_ENTRY_ADDR |
                                           (ucast_type << ALE_UCAST_TYPE_SHIFT);
  *(((u8_t *)ale_entry) + ALE_UCAST_ENTRY_DLR_PORT_BLK_SEC) =
                                  (port_num << ALE_UCAST_ENTRY_PORT_SHIFT) |
                                   (flags & ALE_UCAST_ENTRY_DLR_BLK_SEC_MASK);

  CPSWALETableEntrySet(cpswinst->ale_base, idx, ale_entry);

  return idx;
}

/**
 * Adds an OUI entry in the ALE table.
 * @param cpswinst   The CPSW instance structure pointer
 * @param eth_addr   Ethernet address
 *
 * @return index of the ALE entry added
 *         ERR_VAL if table entry is not free
 */
static err_t
cpswif_ale_OUI_add(struct cpswinst *cpswinst, u8_t *eth_addr) {
  volatile u32_t cnt;
  volatile s32_t idx;
  u32_t ale_entry[ALE_ENTRY_NUM_WORDS] = {0, 0, 0};

  idx = cpswif_ale_entry_match_addr(cpswinst, eth_addr, 0);

  if (ERR_VAL == idx)
    idx = cpswif_ale_entry_match_free(cpswinst);

  if (ERR_VAL == idx)
    idx = cpswif_ale_entry_match_ageable(cpswinst);

  if (ERR_VAL == idx)
    return ERR_VAL;

  for(cnt = 0; cnt < ETHARP_HWADDR_LEN; cnt++) {
    *(((u8_t *)ale_entry) + cnt) = eth_addr[ETHARP_HWADDR_LEN - cnt -1];
  }

  *(((u8_t *)ale_entry) + ALE_UCAST_ENTRY_TYPE) = ALE_ENTRY_ADDR | ALE_ENTRY_OUI;

  CPSWALETableEntrySet(cpswinst->ale_base, idx, ale_entry);

  return idx;
}

/**
 * Deletes an unicast entry in the ALE table.
 * @param cpswinst   The CPSW instance structure pointer
 * @param port_num   The slave port number
 * @param eth_addr   Ethernet address
 *
 * @return index of the ALE entry deleted
 *         ERR_VAL if table entry is not present
 */
static err_t
cpswif_ale_unicastentry_del(struct cpswinst *cpswinst, u32_t port_num,
                            u8_t *eth_addr) {
  volatile s32_t idx;
  u32_t ale_entry[ALE_ENTRY_NUM_WORDS] = {0, 0, 0};

  *(((u8_t *)ale_entry) + ALE_UCAST_ENTRY_TYPE) = ENTRY_FREE;

  idx = cpswif_ale_entry_match_addr(cpswinst, eth_addr, 0);

  if (ERR_VAL == idx)
    return ERR_VAL;

  CPSWALETableEntrySet(cpswinst->ale_base, idx, ale_entry);

  return idx;
}

/**
 * Adds a multicast entry in the ALE table
 * @param cpswinst   The CPSW instance structure pointer
 * @param portmask   The port mask for the port number
 * @param eth_addr   Ethernet Address
 * @param super      Supervisory Packet
 * @param mcast_st   Multicast Forward State
 *
 * @return index of the ALE entry added
 *         ERR_VAL if table entry is not free
 */
static err_t
cpswif_ale_multicastentry_add(struct cpswinst *cpswinst, u32_t portmask,
                              u8_t *eth_addr, u32_t super, u32_t mcast_st) {
  volatile s32_t idx;
  volatile u32_t cnt;
  u32_t ale_entry[ALE_ENTRY_NUM_WORDS] = {0, 0, 0};

  idx = cpswif_ale_entry_match_addr(cpswinst, eth_addr, 0);

  if (ERR_VAL == idx) {
    idx = cpswif_ale_entry_match_free(cpswinst);
  } else {
    /* Get the entry in the ALE table */
    CPSWALETableEntryGet(cpswinst->ale_base, idx, ale_entry);
  }

  if (ERR_VAL == idx)
    idx = cpswif_ale_entry_match_ageable(cpswinst);

  if (ERR_VAL == idx)
    return ERR_VAL;

  for (cnt = 0; cnt < ETHARP_HWADDR_LEN; cnt++) {
    *(((u8_t *)ale_entry) + cnt) = eth_addr[ETHARP_HWADDR_LEN - cnt -1];
  }

  portmask |= (*(((u8_t *)ale_entry) + ALE_MCAST_ENTRY_PORTMASK_SUP) &
                                        ALE_MCAST_ENTRY_PORT_MASK);

  *(((u8_t *)ale_entry) + ALE_MCAST_ENTRY_TYPE_FWD_STATE) =
                          (ALE_ENTRY_ADDR |
                           (mcast_st << ALE_MCAST_ENTRY_TYPE_FWD_STATE_SHIFT));
  *(((u8_t *)ale_entry) + ALE_MCAST_ENTRY_PORTMASK_SUP) &=
                           ~(PORT_MASK << ALE_MCAST_ENTRY_PORTMASK_SHIFT);
  *(((u8_t *)ale_entry) + ALE_MCAST_ENTRY_PORTMASK_SUP) |=
                           (portmask << ALE_MCAST_ENTRY_PORTMASK_SHIFT) |
                            ((super << ALE_MCAST_ENTRY_SUPER_SHIFT) &
                             ALE_MCAST_ENTRY_SUPER_MASK);

  CPSWALETableEntrySet(cpswinst->ale_base, idx, ale_entry);

  return idx;
}

/**
 * Deletes a multicast entry in the ALE table
 * @param cpswinst   The CPSW instance structure pointer
 * @param portmask   The port mask for the port number
 * @param eth_addr   Ethernet Address
 *
 * @return index of the ALE entry deleted
 *         ERR_VAL if table entry is not present
 */
static err_t
cpswif_ale_multicastentry_del(struct cpswinst *cpswinst, u32_t portmask,
                              u8_t *eth_addr) {
  volatile s32_t idx;
  u32_t ale_entry[ALE_ENTRY_NUM_WORDS] = {0, 0, 0};

  idx = cpswif_ale_entry_match_addr(cpswinst, eth_addr, 0);

  if (ERR_VAL == idx)
    return ERR_VAL;

  CPSWALETableEntryGet(cpswinst->ale_base, idx, ale_entry);

  if (portmask) {
    *(((u8_t *)ale_entry) + ALE_MCAST_ENTRY_PORTMASK_SUP) &=
                             ~(PORT_MASK << ALE_MCAST_ENTRY_PORTMASK_SHIFT);
    *(((u8_t *)ale_entry) + ALE_MCAST_ENTRY_PORTMASK_SUP) =
                             (portmask << ALE_MCAST_ENTRY_PORTMASK_SHIFT);
  } else {
    *(((u8_t *)ale_entry) + ALE_MCAST_ENTRY_TYPE_FWD_STATE) = ENTRY_FREE;
  }

  CPSWALETableEntrySet(cpswinst->ale_base, idx, ale_entry);

  return idx;
}

/**
 * Adds the VLAN entry in ALE table
 * @param cpswinst    The CPSW instance structure pointer
 * @param vid         VLAN ID
 * @param port_num    The slave port number
 * @param untag       The force untagged egress
 * @param reg_mcast   The registered MCAST Flood Mask
 * @param unreg_mcast The unregistered MCAST Flood Mask
 *
 * @return index of the ALE entry added
 *         ERR_VAL if table entry is not free
 */
static err_t
cpswif_ale_vlan_add(struct cpswinst *cpswinst, u32_t vid, u32_t port_num,
                             u32_t untag, u32_t reg_mcast, u32_t unreg_mcast) {
  s32_t idx;
  u32_t ale_v_entry[ALE_ENTRY_NUM_WORDS] = {0, 0, 0};

  idx = cpswif_ale_entry_match_vlan(cpswinst, vid);

  if (ERR_VAL == idx) {
    idx = cpswif_ale_entry_match_free(cpswinst);
  } else {
    /* Get the entry in the ALE table */
    CPSWALETableEntryGet(cpswinst->ale_base, idx, ale_v_entry);
  }

  if (ERR_VAL == idx)
    idx = cpswif_ale_entry_match_ageable(cpswinst);

  if (ERR_VAL == idx)
    return ERR_VAL;

  /**
   * Set the bit fields for entry type and VLAN ID.
   */
  *(((u8_t *)ale_v_entry) + ALE_VLAN_ENTRY_ID_BIT0_BIT7) = vid;
  *(((u8_t *)ale_v_entry) + ALE_VLAN_ENTRY_TYPE_ID_BIT8_BIT11) =
                            ((vid >> ALE_VLAN_ENTRY_TYPE_ID_BIT8_BIT11_ALIGN) &
                              MASK_LOWER_4BITS_BYTE) | ALE_ENTRY_VLAN;
  *(((u8_t *)ale_v_entry) + ALE_VLAN_ENTRY_FRC_UNTAG_EGR) = untag;
  *(((u8_t *)ale_v_entry) + ALE_VLAN_ENTRY_MCAST_UNREG) = unreg_mcast;
  *(((u8_t *)ale_v_entry) + ALE_VLAN_ENTRY_MCAST_REG) = reg_mcast;
  *(((u8_t *)ale_v_entry) + ALE_VLAN_ENTRY_MEMBER_LIST) |=
                                   PORT_MASK & INDV_PORT_MASK(port_num);

  /* Set the VLAN entry in the ALE table */
  CPSWALETableEntrySet(cpswinst->ale_base, idx, ale_v_entry);

  return idx;
}

/**
 * Dlelete the VLAN entry in ALE table
 * @param cpswinst   The CPSW instance structure pointer
 * @param vid        VLAN ID
 * @param port_num   The slave port number
 *
 * @return index of the ALE entry deleted
 *         ERR_VAL if table entry is not present
 */
static err_t
cpswif_ale_vlan_del(struct cpswinst *cpswinst, u32_t vid, u32_t port_num) {
  s32_t idx;
  u32_t mask;
  u32_t ale_v_entry[ALE_ENTRY_NUM_WORDS] = {0, 0, 0};

  idx = cpswif_ale_entry_match_vlan(cpswinst, vid);

  if (ERR_VAL == idx)
    return ERR_VAL;

  CPSWALETableEntryGet(cpswinst->ale_base, idx, ale_v_entry);

  /* Set up the VLAN Entry */
  mask = *(((u8_t *)ale_v_entry) + ALE_VLAN_ENTRY_MEMBER_LIST) | PORT_MASK;
  mask &= INDV_PORT_MASK(port_num);

  if (0 == mask)
    return ERR_VAL;

  if (1 == mask) {
      *(((u8_t *)ale_v_entry) + ALE_MCAST_ENTRY_TYPE_FWD_STATE) = ENTRY_FREE;
  } else {
    /* Set up the VLAN Entry */
    *(((u8_t *)ale_v_entry) + ALE_VLAN_ENTRY_MEMBER_LIST) &=
                              ~INDV_PORT_MASK(port_num);
  }

  /* Set the VLAN/Unicast entry in the ALE table */
  CPSWALETableEntrySet(cpswinst->ale_base, idx, ale_v_entry);

  return idx;
}

/**
 * Add the VLAN/UCAST entries in ALE table
 * @param cpswinst   The CPSW instance structure pointer
 * @param vid        VLAN ID
 * @param port_num   The slave port number
 * @param eth_addr   Ethernet address
 * @param flags      Flags Settings
 *                   0x1 - Secure
 *                   0x2 - Block
 *
 * @return index of the ALE entry added
 *         ERR_VAL if table entry is not free
 */
static err_t
cpswif_ale_vlan_add_ucast(struct cpswinst *cpswinst, u32_t vid, u32_t port_num,
                             u8_t *eth_addr, u32_t flags, u32_t ucast_type) {
  s32_t idx;
  u32_t cnt;
  u32_t ale_vu_entry[ALE_ENTRY_NUM_WORDS] = {0, 0, 0};

  idx = cpswif_ale_entry_match_addr(cpswinst, eth_addr, vid);

  if (ERR_VAL == idx)
    idx = cpswif_ale_entry_match_free(cpswinst);

  if (ERR_VAL == idx)
    idx = cpswif_ale_entry_match_ageable(cpswinst);

  if (ERR_VAL == idx)
    return ERR_VAL;

  /**
   * Set the bit fields for entry type and VLAN ID.
   */
  *(((u8_t *)ale_vu_entry) + ALE_VLAN_ENTRY_ID_BIT0_BIT7) = vid;
  *(((u8_t *)ale_vu_entry) + ALE_VLAN_ENTRY_TYPE_ID_BIT8_BIT11) =
                            ((vid >> ALE_VLAN_ENTRY_TYPE_ID_BIT8_BIT11_ALIGN) &
                              MASK_LOWER_4BITS_BYTE) | ALE_ENTRY_VLAN_ADDR |
                              (ucast_type << ALE_UCAST_TYPE_SHIFT);

  for (cnt = 0; cnt < ETHARP_HWADDR_LEN; cnt++) {
    *(((u8_t *)ale_vu_entry) + cnt) = eth_addr[ETHARP_HWADDR_LEN - cnt -1];
  }

  *(((u8_t *)ale_vu_entry) + ALE_UCAST_ENTRY_DLR_PORT_BLK_SEC) =
                                  (port_num << ALE_UCAST_ENTRY_PORT_SHIFT) |
                                   (flags & ALE_UCAST_ENTRY_DLR_BLK_SEC_MASK);

  /* Set the VLAN entry in the ALE table */
  CPSWALETableEntrySet(cpswinst->ale_base, idx, ale_vu_entry);

  return idx;
}

/**
 * Dlelete the VLAN/UCAST entry in ALE table
 * @param cpswinst   The CPSW instance structure pointer
 * @param vid        VLAN ID
 * @param port_num   The slave port number
 *
 * @return index of the ALE entry deleted
 *         ERR_VAL if table entry is not present
 */
static err_t
cpswif_ale_vlan_del_ucast(struct cpswinst *cpswinst, u32_t vid, u32_t port_num,
                             u8_t *eth_addr) {
  volatile s32_t idx;
  u32_t ale_vu_entry[ALE_ENTRY_NUM_WORDS] = {0, 0, 0};

  *(((u8_t *)ale_vu_entry) + ALE_UCAST_ENTRY_TYPE) = ENTRY_FREE;

  idx = cpswif_ale_entry_match_addr(cpswinst, eth_addr, vid);

  if (ERR_VAL == idx)
    return ERR_VAL;

  CPSWALETableEntrySet(cpswinst->ale_base, idx, ale_vu_entry);

  return idx;
}

/**
 * Add the VLAN/MCAST entries in ALE table
 * @param cpswinst   The CPSW instance structure pointer
 * @param vid        VLAN ID
 * @param port_num   The slave port number
 * @param eth_addr   Ethernet address
 * @param super      Supervisory Packet
 * @param mcast_st   Multicast Forward State
 *
 * @return index of the ALE entry added
 *         ERR_VAL if table entry is not free
 */
static err_t
cpswif_ale_vlan_add_mcast(struct cpswinst *cpswinst, u32_t vid, u32_t portmask,
                             u8_t *eth_addr, u32_t super, u32_t mcast_st) {
  s32_t idx;
  u32_t cnt;
  u32_t ale_vm_entry[ALE_ENTRY_NUM_WORDS] = {0, 0, 0};

  idx = cpswif_ale_entry_match_addr(cpswinst, eth_addr, vid);

  if (ERR_VAL == idx) {
    idx = cpswif_ale_entry_match_free(cpswinst);
  } else {
    /* Get the entry in the ALE table */
    CPSWALETableEntryGet(cpswinst->ale_base, idx, ale_vm_entry);
  }

  if (ERR_VAL == idx)
    idx = cpswif_ale_entry_match_ageable(cpswinst);

  if (ERR_VAL == idx)
    return ERR_VAL;

  /**
   * Set the bit fields for entry type and VLAN ID.
   */
  *(((u8_t *)ale_vm_entry) + ALE_VLAN_ENTRY_ID_BIT0_BIT7) = vid;
  *(((u8_t *)ale_vm_entry) + ALE_VLAN_ENTRY_TYPE_ID_BIT8_BIT11) =
                            ((vid >> ALE_VLAN_ENTRY_TYPE_ID_BIT8_BIT11_ALIGN) &
                              MASK_LOWER_4BITS_BYTE);

  for (cnt = 0; cnt < ETHARP_HWADDR_LEN; cnt++) {
    *(((u8_t *)ale_vm_entry) + cnt) = eth_addr[ETHARP_HWADDR_LEN - cnt -1];
  }

  portmask |= (*(((u8_t *)ale_vm_entry) + ALE_MCAST_ENTRY_PORTMASK_SUP) &
                                           ALE_MCAST_ENTRY_PORT_MASK);

  *(((u8_t *)ale_vm_entry) + ALE_MCAST_ENTRY_TYPE_FWD_STATE) |=
                          (ALE_ENTRY_VLAN_ADDR |
                           (mcast_st << ALE_MCAST_ENTRY_TYPE_FWD_STATE_SHIFT));
  *(((u8_t *)ale_vm_entry) + ALE_MCAST_ENTRY_PORTMASK_SUP) &=
                              ~(PORT_MASK << ALE_MCAST_ENTRY_PORTMASK_SHIFT);
  *(((u8_t *)ale_vm_entry) + ALE_MCAST_ENTRY_PORTMASK_SUP) |=
                             (portmask << ALE_MCAST_ENTRY_PORTMASK_SHIFT) |
                              ((super << ALE_MCAST_ENTRY_SUPER_SHIFT) &
                               ALE_MCAST_ENTRY_SUPER_MASK);

  /* Set the VLAN entry in the ALE table */
  CPSWALETableEntrySet(cpswinst->ale_base, idx, ale_vm_entry);

  return idx;
}

/**
 * Deletes a vlan multicast entry in the ALE table
 * @param cpswinst   The CPSW instance structure pointer
 * @param vid        VLAN ID
 * @param portmask   The port mask for the port number
 * @param eth_addr   Ethernet Address
 *
 * @return index of the ALE entry deleted
 *         ERR_VAL if table entry is not present
 */
static err_t
cpswif_ale_vlan_del_mcast(struct cpswinst *cpswinst, u32_t vid, u32_t portmask,
                              u8_t *eth_addr) {
  volatile s32_t idx;
  u32_t ale_vm_entry[ALE_ENTRY_NUM_WORDS] = {0, 0, 0};

  idx = cpswif_ale_entry_match_addr(cpswinst, eth_addr, vid);

  if (ERR_VAL == idx)
    return ERR_VAL;

  CPSWALETableEntryGet(cpswinst->ale_base, idx, ale_vm_entry);

  if (portmask) {
    *(((u8_t *)ale_vm_entry) + ALE_MCAST_ENTRY_PORTMASK_SUP) &=
                                ~(PORT_MASK << ALE_MCAST_ENTRY_PORTMASK_SHIFT);
    *(((u8_t *)ale_vm_entry) + ALE_MCAST_ENTRY_PORTMASK_SUP) =
                                (portmask << ALE_MCAST_ENTRY_PORTMASK_SHIFT);
  } else {
    *(((u8_t *)ale_vm_entry) + ALE_MCAST_ENTRY_TYPE_FWD_STATE) = ENTRY_FREE;
  }

  CPSWALETableEntrySet(cpswinst->ale_base, idx, ale_vm_entry);

  return idx;
}

#endif  /* CPSW_SWITCH_CONFIG */

/* Single owned DMA buffer in each direction; the stack receives a copy. */
static err_t
cpswif_output(struct netif *netif, struct pbuf *p)
{
  struct cpswportif *port = netif->state;
  struct cpswinst *inst = &cpsw_inst_data[port->inst_num];
  volatile struct cpdma_tx_bd *bd = (void *)inst->cppi_ram_base;
  u32_t length;
  if (p == NULL || p->tot_len > sizeof(minimal_tx_buffer)) return ERR_VAL;
  eth0_tx_isr();
  if (minimal_tx_active) { ++net_tx_busy; return ERR_MEM; }
  length = p->tot_len;
  if (pbuf_copy_partial(p, minimal_tx_buffer, (u16_t)length, 0) != length)
    return ERR_VAL;
  if (length < MIN_PKT_LEN) {
    memset(minimal_tx_buffer + length, 0, MIN_PKT_LEN - length);
    length = MIN_PKT_LEN;
  }
  /* One private, contiguous TX buffer. No pbuf ownership/refcount queue. */
  bd->next = NULL;
  bd->bufptr = (u32_t)minimal_tx_buffer;
  bd->bufoff_len = length;
  bd->pbuf = NULL;
  __asm__ volatile("dsb sy" ::: "memory");
  bd->flags_pktlen = length | CPDMA_BUF_DESC_SOP | CPDMA_BUF_DESC_EOP
      | CPDMA_BUF_DESC_OWNER | CPDMA_BUF_DESC_TO_PORT(port->port_num);
  minimal_tx_active = 1;
  __asm__ volatile("dsb sy" ::: "memory");
  ethDMA_TxHdrDescPWr(inst->cpdma_base, (u32_t)bd, 0);
  return ERR_OK;
}

/**
 * Configures PHY link for a port
 * @param cpswif  The CPSW interface structure pointer
 * @param slv_port_num  The slave port number
 *
 * @return ERR_OK    if link configurations are successful
 *                   an error status if failed
 */
static err_t
cpswif_phylink_config(struct cpswportif *port, u32_t slave)
{
  struct cpswinst *inst = &cpsw_inst_data[port->inst_num];
  struct minimal_phy_state state;
  unsigned int mode;
  int result = minimal_phy_init(inst->mdio_base,
                                inst->port[slave - 1].phy_addr, &state);
  ConsolePrintf("PHY init resultado=%d\r\n", result);
  if (result != 0) return ERR_CONN;
  inst->port[slave - 1].phy_addr = state.address;
  mode = state.full_duplex ? CPSW_SLIVER_NON_GIG_FULL_DUPLEX
                           : CPSW_SLIVER_NON_GIG_HALF_DUPLEX;
  if (state.speed == 10) mode |= CPSW_SLIVER_INBAND;
  CPSWSlTransferModeSet(inst->port[slave - 1].sliver_base, mode);
  CPSWSlRGMIIEnable(inst->port[slave - 1].sliver_base);
  ConsolePrintf("CPSW MACCONTROL=0x%x\r\n",
                *(volatile unsigned int *)(inst->port[slave - 1].sliver_base + 4U));
  return ERR_OK;
}

/**
 * Initializes the CPSW port
 * @param netif   The cpsw interface
 *
 * @return ERR_OK    if port initialization is successful
 *                   an error status if failed
 */
static err_t
cpswif_port_init(struct netif *netif) {
  struct cpswportif *cpswif = (struct cpswportif*)(netif->state);
  u32_t temp;
  err_t err;

#ifdef CPSW_DUAL_MAC_MODE
  struct cpswinst *cpswinst = &cpsw_inst_data[cpswif->inst_num];
  u32_t curr_port = cpswif->port_num;
#endif

  /* set MAC hardware address length */
  netif->hwaddr_len = ETHARP_HWADDR_LEN;

  /* set MAC hardware address */
  for(temp = 0; temp < ETHARP_HWADDR_LEN; temp++) {
    netif->hwaddr[temp] = cpswif->eth_addr[temp];
  }

  /* maximum transfer unit */
  netif->mtu = MAX_TRANSFER_UNIT;

  /* device capabilities */
  /* don't set NETIF_FLAG_ETHARP if this device is not an ethernet one */
  netif->flags = NETIF_FLAG_BROADCAST | NETIF_FLAG_ETHARP | NETIF_FLAG_LINK_UP;

#ifdef CPSW_DUAL_MAC_MODE
  /* Set the ethernet address for the port */
  CPSWPortSrcAddrSet(cpswinst->port[curr_port - 1].port_base,
                    (u8_t *)(&(cpswif->eth_addr)));

  /**
   * For Dual Mac mode, configure port0 and port1 for one VLAN ID;
   * port0 and port2 for a different VLAN ID. Here we choose the
   * port number as VLAN ID.
   */
  CPSWPortVLANConfig(cpswinst->port[curr_port - 1].port_base, curr_port, 0, 0);

  cpswif_port_to_host_vlan_cfg(cpswinst, curr_port,
                               (u8_t *)(&(cpswif->eth_addr)));

  err = cpswif_phylink_config(cpswif, curr_port);

#else
  err = cpswif_phylink_config(cpswif, 1);
  err = err & (cpswif_phylink_config(cpswif, 2));

#endif

  return err;
}

/**
 * This function intializes the CPDMA.
 * The CPPI RAM will be initialized for transmit and receive
 * buffer descriptor rings.
 *
 * @param cpswinst   The CPSW instance structure pointer
 * @return None
 */
static void
cpswif_cpdma_init(struct cpswinst *inst)
{
  volatile struct cpdma_tx_bd *tx = (void *)inst->cppi_ram_base;
  volatile struct cpdma_rx_bd *rx = (void *)(inst->cppi_ram_base + (SIZE_CPPI_RAM >> 1));
  tx->next = NULL;
  tx->flags_pktlen = 0;
  minimal_tx_active = 0;
  rx->next = NULL;
  rx->bufptr = (u32_t)minimal_rx_buffer;
  rx->bufoff_len = sizeof(minimal_rx_buffer);
  rx->pbuf = NULL;
  inst->rxch.recv_head = rx;
  __asm__ volatile("dsb sy" ::: "memory");
  rx->flags_pktlen = CPDMA_BUF_DESC_OWNER;
  __asm__ volatile("dsb sy" ::: "memory");
  ethDMA_RxHdrDescPWr(inst->cpdma_base, (u32_t)rx, 0);
}

/**
 * In this function, the hardware should be initialized.
 * Called from cpswif_init().
 *
 * @param cpswportif  The CPSW port interface structure pointer
 * @return None
 */
static void
cpswif_inst_init(struct cpswportif *cpswif){
  u32_t inst_num = cpswif->inst_num;
  struct cpswinst *cpswinst = &cpsw_inst_data[inst_num];

  /* Reset the different modules */
  CPSWSSReset(cpswinst->ss_base);
  CPSWWrReset(cpswinst->wrpr_base);
  CPSWSlReset(cpswinst->port[PORT_1].sliver_base);
  CPSWSlReset(cpswinst->port[PORT_2].sliver_base);
  ethDMA_reset(cpswinst->cpdma_base);

  /* Initialize MDIO */
  MDIOInit(cpswinst->mdio_base, MDIO_FREQ_INPUT, MDIO_FREQ_OUTPUT);
  /* Allow the hardware scan time to observe all 32 Clause 22 addresses. */
  tim_delay(50);

  CPSWALEInit(cpswinst->ale_base);

  /* Set the port 0, 1 and 2 states to FORWARD */
  CPSWALEPortStateSet(cpswinst->ale_base, 0, CPSW_ALE_PORT_STATE_FWD);
  CPSWALEPortStateSet(cpswinst->ale_base, 1, CPSW_ALE_PORT_STATE_FWD);
  CPSWALEPortStateSet(cpswinst->ale_base, 2, CPSW_ALE_PORT_STATE_FWD);

#ifdef CPSW_DUAL_MAC_MODE
  /* For Dual Mac Mode, Configure for VLAN Aware Mode */
  CPSWALEVLANAwareSet(cpswinst->ale_base);
  CPSWHostPortDualMacModeSet(cpswinst->host_port_base);

#else  /*CPSW_DUAL_MAC_MODE */
  /* For normal CPSW switch mode, set multicast entry. */
  u8_t bcast_addr[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
  cpswif_ale_multicastentry_set(cpswinst,
                                PORT_0_MASK | PORT_1_MASK | PORT_2_MASK,
                                bcast_addr);
  cpswif_ale_unicastentry_set(cpswinst, 0,
                              (u8_t *)(&(cpswif->eth_addr)));

  /* Set the ethernet address for both the ports */
  CPSWPortSrcAddrSet(cpswinst->port[0].port_base,
                    (u8_t *)(&(cpswif->eth_addr)));
  CPSWPortSrcAddrSet(cpswinst->port[1].port_base,
                    (u8_t *)(&(cpswif->eth_addr)));

#endif /*CPSW_DUAL_MAC_MODE */

  /* Enable the statistics. Lets see in case we come across any issues */
  CPSWStatisticsEnable(cpswinst->ss_base);

  /* Initialize the buffer descriptors for CPDMA */
  cpswif_cpdma_init(cpswinst);

  /* Acknowledge receive and transmit interrupts for proper interrupt pulsing*/
  ethDMA_EOIVecWr(cpswinst->cpdma_base, CPSW_EOI_TX_PULSE);
  ethDMA_EOIVecWr(cpswinst->cpdma_base, CPSW_EOI_RX_PULSE);

  /* Enable the transmission and reception */
  ethDMA_TxEnab(cpswinst->cpdma_base);
  ethDMA_RxEnab(cpswinst->cpdma_base);

  /* Enable the interrupts for channel 0 and for control core 0 */
  ethDMA_TxIntEnab(cpswinst->cpdma_base, 0);
  CPSWWrCoreIntEnable(cpswinst->wrpr_base, 0, 0, CPSW_CORE_INT_TX_PULSE);

  ethDMA_RxIntEnab(cpswinst->cpdma_base, 0);
  CPSWWrCoreIntEnable(cpswinst->wrpr_base, 0, 0, CPSW_CORE_INT_RX_PULSE);
}

/**
 * Should be called at the beginning of the program to set up the
 * network interface. It calls the functions cpswif_inst_init() and
 * cpswif_port_init() to do low level initializations
 *
 * @param netif     The lwip network interface structure for this ethernetif
 * @return ERR_OK   If the interface is initialized
 *                  any other err_t on error
 */
err_t
cpswif_init(struct netif *netif)
{
  struct cpswportif *cpswif = (struct cpswportif*)(netif->state);
  static u32_t inst_init_flag = 0;
  u32_t inst_num = cpswif->inst_num;

#if LWIP_NETIF_HOSTNAME
  /* Initialize interface hostname */
  netif->hostname = "lwip";
#endif /* LWIP_NETIF_HOSTNAME */

  /**
   * Initialize the snmp variables and counters inside the struct netif.
   * The last argument should be replaced with your link speed, in units
   * of bits per second.
   */
  NETIF_INIT_SNMP(netif, snmp_ifType_ethernet_csmacd, 10000000);

  netif->name[0] = IFNAME0;  // n!
  netif->name[1] = IFNAME1;  // n!
  
  /* let us use the interface number to identify netif */
#ifdef CPSW_DUAL_MAC_MODE
  netif->num = (u8_t)(((cpswif->inst_num * MAX_SLAVEPORT_PER_INST)
                      + cpswif->port_num - 1) & 0xFF);
#else
  netif->num = (u8_t)(cpswif->inst_num);
#endif

  /**
   * We directly use etharp_output() here to save a function call.
   * You can instead declare your own function an call etharp_output()
   * from it if you have to do some checks before sending (e.g. if link
   * is available...)
   */
  netif->output = etharp_output;
  netif->linkoutput = cpswif_output;

  /**
   * Initialize an instance only once. Port initialization will be
   * done separately.
   */
  if(((inst_init_flag >> inst_num) & 0x01) == 0) {
    cpswif_inst_config(cpswif);
    cpswif_inst_init(cpswif);
    inst_init_flag |= (1 << inst_num);
  }

  if(cpswif_port_init(netif) != ERR_OK) {
    return ERR_CONN;
  }

  return ERR_OK;
}

//
// ethernet switch 0   Receive Interrupt Service Routine - DMA completion
//
void eth0_rx_isr(void)
{
  struct cpswinst *inst = &cpsw_inst_data[0];
  volatile struct cpdma_rx_bd *bd = inst->rxch.recv_head;
  u32_t flags = bd->flags_pktlen;
  u32_t length = flags & CPDMA_BD_PKTLEN_MASK;
  u32_t port = (flags & CPDMA_BUF_DESC_FROM_PORT) >> CPDMA_BUF_DESC_FROM_PORT_SHIFT;
  struct pbuf *packet = NULL;
  if (flags & CPDMA_BUF_DESC_OWNER) return;
  __asm__ volatile("dsb sy" ::: "memory");
  if (port == 1 && length >= 14 && length <= PBUF_LEN_MAX &&
      (flags & (CPDMA_BUF_DESC_SOP | CPDMA_BUF_DESC_EOP)) ==
                (CPDMA_BUF_DESC_SOP | CPDMA_BUF_DESC_EOP)) {
    /* Place Ethernet at +2 so its 14-byte header leaves IPv4 word-aligned.
       SCTLR.A may still require alignment when the handoff disables MMU. */
    packet = pbuf_alloc(PBUF_RAW, (u16_t)(length + 2U), PBUF_POOL);
    if (packet != NULL && (pbuf_header(packet, -2) != 0 ||
        pbuf_take(packet, minimal_rx_buffer, (u16_t)length) != ERR_OK)) {
      pbuf_free(packet);
      packet = NULL;
    }
  }
  /* DMA can only reuse its own buffer after the complete frame was copied. */
  ethDMA_RxCPWr(inst->cpdma_base, 0, (u32_t)bd);
  bd->next = NULL;
  bd->bufptr = (u32_t)minimal_rx_buffer;
  bd->bufoff_len = sizeof(minimal_rx_buffer);
  __asm__ volatile("dsb sy" ::: "memory");
  bd->flags_pktlen = CPDMA_BUF_DESC_OWNER;
  __asm__ volatile("dsb sy" ::: "memory");
  ethDMA_RxHdrDescPWr(inst->cpdma_base, (u32_t)bd, 0);
  ethDMA_EOIVecWr(inst->cpdma_base, CPSW_EOI_RX_PULSE);
  if (packet != NULL) {
    ++net_rx_frames;
    if (ethernet_input(packet, &cpswNetIF[0]) != ERR_OK) {
      ++net_drops;
      pbuf_free(packet);
    }
  } else {
    ++net_drops;
  }
}

//
// ethernet switch 0   Transmit Interrupt Service Routine - DMA completion
//
void eth0_tx_isr(void)
{
  struct cpswinst *inst = &cpsw_inst_data[0];
  volatile struct cpdma_tx_bd *bd = (void *)inst->cppi_ram_base;
  if (!minimal_tx_active) return;
  if ((bd->flags_pktlen & CPDMA_BUF_DESC_OWNER) != 0) return;
  __asm__ volatile("dsb sy" ::: "memory");
  ethDMA_TxCPWr(inst->cpdma_base, 0, (u32_t)bd);
  ethDMA_EOIVecWr(inst->cpdma_base, CPSW_EOI_TX_PULSE);
  minimal_tx_active = 0;
  ++net_tx_frames;
}

u32_t
cpswif_link_status(u32_t inst_num, u32_t slv_port_num) {

  struct cpswinst *cpswinst = &cpsw_inst_data[inst_num];

  return minimal_phy_link_status(cpswinst->mdio_base,
                                  cpswinst->port[slv_port_num - 1].phy_addr);
}

void minimal_cpsw_poll(void)
{
  struct cpswinst *inst = &cpsw_inst_data[0];
  volatile struct cpdma_rx_bd *bd;
  net_stage = 101;
  eth0_tx_isr();
  net_stage = 102;
  bd = inst->rxch.recv_head;
  if (bd != NULL && (bd->flags_pktlen & CPDMA_BUF_DESC_OWNER) == 0) {
    __asm__ volatile("dsb sy" ::: "memory");
    eth0_rx_isr();
  }
  net_stage = 103;
  eth0_tx_isr();
}
