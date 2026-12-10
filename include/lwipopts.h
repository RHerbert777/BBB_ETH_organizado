#ifndef __LWIPOPTS_H__
#define __LWIPOPTS_H__
/* Preincluded by this Makefile; overrides the legacy project's options. */
#define NO_SYS 1
#define NO_SYS_NO_TIMERS 1
#define SYS_LIGHTWEIGHT_PROT 0
#define LWIP_TCP 0
#define LWIP_UDP 1
#define LWIP_ICMP 1
#define LWIP_ARP 1
#define LWIP_RAW 0
#define LWIP_DHCP 0
#define LWIP_AUTOIP 0
#define LWIP_DNS 0
#define LWIP_IGMP 0
#define LWIP_SNMP 0
#define LWIP_NETCONN 0
#define LWIP_SOCKET 0
#define LWIP_STATS 0
#define LWIP_NETIF_HOSTNAME 0
#define PPP_SUPPORT 0
#define IP_REASSEMBLY 0
#define IP_FRAG 0
#define MEM_ALIGNMENT 4
#define MEM_SIZE (32 * 1024)
#define MEMP_NUM_UDP_PCB 4
#define MEMP_NUM_PBUF 64
#define PBUF_POOL_SIZE 16
#define PBUF_POOL_BUFSIZE 1536
#define PBUF_LINK_HLEN 14
#define ETH_PAD_SIZE 0
#define ARP_QUEUEING 1
#define MEMP_NUM_ARP_QUEUE 8
#define CPSW_DUAL_MAC_MODE
/* D-cache remains OFF: no cache maintenance or separate cache-aligned pools. */
#endif
