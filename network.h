#ifndef MINIMAL_NETWORK_H
#define MINIMAL_NETWORK_H
#include <stdint.h>
extern volatile uint32_t net_rx_frames, net_tx_frames, net_drops, net_tx_busy;
int network_init(void);
void network_poll(void);
void network_arp_tick(void);
#endif
