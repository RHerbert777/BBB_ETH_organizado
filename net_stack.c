/**
*  \file lwiplib.c
*
*  \brief lwip related initializations
*/

/*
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


/* Reduced core, single execution context, no libc/RTOS/TCP applications. */
#include "platform.h"
#include "network.h"
#include "lwip/init.h"
#include "lwip/netif.h"
#include "lwip/ip.h"
#include "netif/cpswif.h"
#include "lwiplib.h"
#include "bbb_main.h"

struct netif cpswNetIF[MAX_CPSW_INST * MAX_SLAVEPORT_PER_INST];
static struct cpswportif minimal_port;
#include "src/core/def.c"
#include "src/core/init.c"
#include "src/core/mem.c"
#include "src/core/memp.c"
#include "src/core/netif.c"
#include "src/core/pbuf.c"
#include "src/core/udp.c"
#include "src/core/ipv4/icmp.c"
#include "src/core/ipv4/inet.c"
#include "src/core/ipv4/inet_chksum.c"
#include "src/core/ipv4/ip.c"
#include "src/core/ipv4/ip_addr.c"
#include "src/netif/etharp.c"
#include "cpswif_min.c"

static err_t minimal_netif_init(struct netif *interface)
{
  err_t result = cpswif_init(interface);
  ConsolePrintf("cpswif_init resultado=%d\r\n", (int)result);
  return result;
}

int network_init(void)
{
  struct ip_addr address, mask, gateway;
  unsigned char raw_mac[6];
  unsigned int i;
  err_t status;
  static const char digits[] = "0123456789abcdef";
  net_stage = 11;
  if (eth_init() != 0) return -1;
  net_stage = 12;
  lwip_init();
  MACAddrGet(0, raw_mac);
  minimal_port.inst_num = 0;
  minimal_port.port_num = 1;
  serial_puts("MAC: ");
  for (i = 0; i < 6; ++i) {
    unsigned char b = raw_mac[5-i];
    char text[4] = { digits[b>>4], digits[b&15], i==5 ? '\r' : ':', 0 };
    minimal_port.eth_addr[i] = b;
    serial_puts(text);
  }
  serial_puts("\n");
  IP4_ADDR(&address, 192, 168, 1, 2);
  IP4_ADDR(&mask, 255, 255, 255, 0);
  IP4_ADDR(&gateway, 0, 0, 0, 0);
  net_stage = 13;
  if (netif_add(&cpswNetIF[0], &address, &mask, &gateway,
                &minimal_port, minimal_netif_init, ip_input) == NULL) return -2;
  netif_set_default(&cpswNetIF[0]);
  netif_set_up(&cpswNetIF[0]);
  status = (err_t)cpswif_link_status(0, 1);
  ConsolePrintf("PHY link=%u\r\n", (unsigned int)status);
  return 0;
}
void network_poll(void) { minimal_cpsw_poll(); }
void network_arp_tick(void) { etharp_tmr(); }
