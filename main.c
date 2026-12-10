/* Minimal BBB Ethernet: static IPv4, ICMP echo, UDP echo. */
#include <stdint.h>
#include "platform.h"
#include "network.h"
#include "lwip/udp.h"
#include "lwip/pbuf.h"
#include "lwip/ip_addr.h"

#define UDP_PORT 49152
#define UDP_MAX_PAYLOAD 512

volatile uint32_t net_stage;
static uint32_t udp_received, udp_replied, udp_errors;

static void udp_echo(void *arg, struct udp_pcb *pcb, struct pbuf *p,
                     struct ip_addr *address, uint16_t port)
{
    struct pbuf *reply;
    err_t status;
    (void)arg;
    net_stage = 110;
    if (p == 0) return;
    ++udp_received;
    if (p->tot_len == 0 || p->tot_len > UDP_MAX_PAYLOAD) {
        ++udp_errors;
        pbuf_free(p);
        return;
    }
    reply = pbuf_alloc(PBUF_TRANSPORT, p->tot_len, PBUF_RAM);
    if (reply == 0) {
        ++udp_errors;
        pbuf_free(p);
        return;
    }
    status = pbuf_copy(reply, p);
    if (status == ERR_OK) {
        net_stage = 120;
        status = udp_sendto(pcb, reply, address, port);
    }
    if (status == ERR_OK) ++udp_replied;
    else {
        ++udp_errors;
        ConsolePrintf("UDP erro numerico=%d\r\n", (int)status);
    }
    pbuf_free(reply);
    pbuf_free(p);
    net_stage = 100;
}

void main(void)
{
    struct udp_pcb *pcb;
    struct ip_addr any_address;
    uint32_t last_arp, last_status;
    err_t status;
    int network_result;

    serial_puts("\r\nBBB MINIMO: ping + UDP echo, polling, build 3\r\n");
    net_stage = 1;
    platform_init();
    net_stage = 10;
    serial_puts("[1] Inicializando Ethernet/PHY/lwIP\r\n");
    network_result = network_init();
    if (network_result != 0) {
        ConsolePrintf("ERRO: inicializacao Ethernet codigo=%d; veja diagnostico PHY acima.\r\n", network_result);
        for (;;) {}
    }
    net_stage = 20;
    pcb = udp_new();
    if (pcb == 0) {
        serial_puts("ERRO: udp_new sem memoria\r\n");
        for (;;) {}
    }
    any_address.addr = 0;
    status = udp_bind(pcb, &any_address, UDP_PORT);
    if (status != ERR_OK) {
        ConsolePrintf("ERRO: udp_bind=%d\r\n", (int)status);
        for (;;) {}
    }
    udp_recv(pcb, udp_echo, 0);
    serial_puts("[2] PRONTO: 192.168.1.2/24, UDP echo porta 49152\r\n");
    serial_puts("Sem envio automatico. Aguardando ping e datagramas do PC.\r\n");
    last_arp = last_status = millis();
    for (;;) {
        uint32_t now;
        net_stage = 100;
        network_poll();
        now = millis();
        if ((uint32_t)(now - last_arp) >= 5000U) {
            last_arp = now;
            net_stage = 130;
            network_arp_tick();
        }
        if ((uint32_t)(now - last_status) >= 5000U) {
            last_status = now;
            ConsolePrintf("VIVO rx=%u tx=%u drop=%u busy=%u udp_rx=%u udp_tx=%u udp_err=%u\r\n",
                (unsigned int)net_rx_frames, (unsigned int)net_tx_frames,
                (unsigned int)net_drops, (unsigned int)net_tx_busy,
                (unsigned int)udp_received, (unsigned int)udp_replied,
                (unsigned int)udp_errors);
        }
    }
}
