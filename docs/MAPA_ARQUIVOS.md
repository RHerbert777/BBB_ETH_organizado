# Mapa dos arquivos mantidos

Somente o Makefile teve seu conteudo ajustado.
Os fontes C, Assembly e headers foram copiados sem alteracoes, com SHA-256 no manifesto.

| Origem | Destino | Papel |
| --- | --- | --- |
| `drivers/eth.s` | `drivers/eth.s` | Unidade compilada |
| `drivers_C/eth_hwif.c` | `drivers_C/eth_hwif.c` | Unidade compilada |
| `drivers_C/include/bbb_main.h` | `drivers_C/include/bbb_main.h` | Header acessado pelo compilador |
| `drivers_C/include/beaglebone.h` | `drivers_C/include/beaglebone.h` | Header acessado pelo compilador |
| `drivers_C/include/eth_hwif.h` | `drivers_C/include/eth_hwif.h` | Header acessado pelo compilador |
| `drivers_C/include/hw_cm_per.h` | `drivers_C/include/hw_cm_per.h` | Header acessado pelo compilador |
| `drivers_C/include/hw_control_AM335x.h` | `drivers_C/include/hw_control_AM335x.h` | Header acessado pelo compilador |
| `drivers_C/include/hw_cpsw_ale.h` | `drivers_C/include/hw_cpsw_ale.h` | Header acessado pelo compilador |
| `drivers_C/include/hw_cpsw_cpdma.h` | `drivers_C/include/hw_cpsw_cpdma.h` | Header acessado pelo compilador |
| `drivers_C/include/hw_cpsw_port.h` | `drivers_C/include/hw_cpsw_port.h` | Header acessado pelo compilador |
| `drivers_C/include/hw_cpsw_sl.h` | `drivers_C/include/hw_cpsw_sl.h` | Header acessado pelo compilador |
| `drivers_C/include/hw_cpsw_ss.h` | `drivers_C/include/hw_cpsw_ss.h` | Header acessado pelo compilador |
| `drivers_C/include/hw_cpsw_wr.h` | `drivers_C/include/hw_cpsw_wr.h` | Header acessado pelo compilador |
| `drivers_C/include/hw_intc.h` | `drivers_C/include/hw_intc.h` | Header acessado pelo compilador |
| `drivers_C/include/hw_mdio.h` | `drivers_C/include/hw_mdio.h` | Header acessado pelo compilador |
| `drivers_C/include/hw_types.h` | `drivers_C/include/hw_types.h` | Header acessado pelo compilador |
| `drivers_C/include/interrupt.h` | `drivers_C/include/interrupt.h` | Header acessado pelo compilador |
| `drivers_C/include/mdio.h` | `drivers_C/include/mdio.h` | Header acessado pelo compilador |
| `drivers_C/include/phy.h` | `drivers_C/include/phy.h` | Header acessado pelo compilador |
| `lwip/ports/cpsw/include/arch/cc.h` | `lwip/ports/cpsw/include/arch/cc.h` | Header acessado pelo compilador |
| `lwip/ports/cpsw/include/arch/perf.h` | `lwip/ports/cpsw/include/arch/perf.h` | Header acessado pelo compilador |
| `lwip/ports/cpsw/include/lwiplib.h` | `lwip/ports/cpsw/include/lwiplib.h` | Header acessado pelo compilador |
| `lwip/ports/cpsw/include/netif/cpswif.h` | `lwip/ports/cpsw/include/netif/cpswif.h` | Header acessado pelo compilador |
| `lwip/src/core/def.c` | `lwip/src/core/def.c` | C incluido por outro fonte |
| `lwip/src/core/init.c` | `lwip/src/core/init.c` | C incluido por outro fonte |
| `lwip/src/core/ipv4/icmp.c` | `lwip/src/core/ipv4/icmp.c` | C incluido por outro fonte |
| `lwip/src/core/ipv4/inet.c` | `lwip/src/core/ipv4/inet.c` | C incluido por outro fonte |
| `lwip/src/core/ipv4/inet_chksum.c` | `lwip/src/core/ipv4/inet_chksum.c` | C incluido por outro fonte |
| `lwip/src/core/ipv4/ip.c` | `lwip/src/core/ipv4/ip.c` | C incluido por outro fonte |
| `lwip/src/core/ipv4/ip_addr.c` | `lwip/src/core/ipv4/ip_addr.c` | C incluido por outro fonte |
| `lwip/src/core/mem.c` | `lwip/src/core/mem.c` | C incluido por outro fonte |
| `lwip/src/core/memp.c` | `lwip/src/core/memp.c` | C incluido por outro fonte |
| `lwip/src/core/netif.c` | `lwip/src/core/netif.c` | C incluido por outro fonte |
| `lwip/src/core/pbuf.c` | `lwip/src/core/pbuf.c` | C incluido por outro fonte |
| `lwip/src/core/udp.c` | `lwip/src/core/udp.c` | C incluido por outro fonte |
| `lwip/src/include/ipv4/lwip/autoip.h` | `lwip/src/include/ipv4/lwip/autoip.h` | Header acessado pelo compilador |
| `lwip/src/include/ipv4/lwip/icmp.h` | `lwip/src/include/ipv4/lwip/icmp.h` | Header acessado pelo compilador |
| `lwip/src/include/ipv4/lwip/igmp.h` | `lwip/src/include/ipv4/lwip/igmp.h` | Header acessado pelo compilador |
| `lwip/src/include/ipv4/lwip/inet.h` | `lwip/src/include/ipv4/lwip/inet.h` | Header acessado pelo compilador |
| `lwip/src/include/ipv4/lwip/inet_chksum.h` | `lwip/src/include/ipv4/lwip/inet_chksum.h` | Header acessado pelo compilador |
| `lwip/src/include/ipv4/lwip/ip.h` | `lwip/src/include/ipv4/lwip/ip.h` | Header acessado pelo compilador |
| `lwip/src/include/ipv4/lwip/ip_addr.h` | `lwip/src/include/ipv4/lwip/ip_addr.h` | Header acessado pelo compilador |
| `lwip/src/include/ipv4/lwip/ip_frag.h` | `lwip/src/include/ipv4/lwip/ip_frag.h` | Header acessado pelo compilador |
| `lwip/src/include/lwip/api.h` | `lwip/src/include/lwip/api.h` | Header acessado pelo compilador |
| `lwip/src/include/lwip/api_msg.h` | `lwip/src/include/lwip/api_msg.h` | Header acessado pelo compilador |
| `lwip/src/include/lwip/arch.h` | `lwip/src/include/lwip/arch.h` | Header acessado pelo compilador |
| `lwip/src/include/lwip/debug.h` | `lwip/src/include/lwip/debug.h` | Header acessado pelo compilador |
| `lwip/src/include/lwip/def.h` | `lwip/src/include/lwip/def.h` | Header acessado pelo compilador |
| `lwip/src/include/lwip/dhcp.h` | `lwip/src/include/lwip/dhcp.h` | Header acessado pelo compilador |
| `lwip/src/include/lwip/dns.h` | `lwip/src/include/lwip/dns.h` | Header acessado pelo compilador |
| `lwip/src/include/lwip/err.h` | `lwip/src/include/lwip/err.h` | Header acessado pelo compilador |
| `lwip/src/include/lwip/init.h` | `lwip/src/include/lwip/init.h` | Header acessado pelo compilador |
| `lwip/src/include/lwip/lwipopts.h` | `lwip/src/include/lwip/lwipopts.h` | Header acessado pelo compilador |
| `lwip/src/include/lwip/mem.h` | `lwip/src/include/lwip/mem.h` | Header acessado pelo compilador |
| `lwip/src/include/lwip/memp.h` | `lwip/src/include/lwip/memp.h` | Header acessado pelo compilador |
| `lwip/src/include/lwip/memp_std.h` | `lwip/src/include/lwip/memp_std.h` | Header acessado pelo compilador |
| `lwip/src/include/lwip/netif.h` | `lwip/src/include/lwip/netif.h` | Header acessado pelo compilador |
| `lwip/src/include/lwip/netifapi.h` | `lwip/src/include/lwip/netifapi.h` | Header acessado pelo compilador |
| `lwip/src/include/lwip/opt.h` | `lwip/src/include/lwip/opt.h` | Header acessado pelo compilador |
| `lwip/src/include/lwip/pbuf.h` | `lwip/src/include/lwip/pbuf.h` | Header acessado pelo compilador |
| `lwip/src/include/lwip/raw.h` | `lwip/src/include/lwip/raw.h` | Header acessado pelo compilador |
| `lwip/src/include/lwip/snmp.h` | `lwip/src/include/lwip/snmp.h` | Header acessado pelo compilador |
| `lwip/src/include/lwip/snmp_msg.h` | `lwip/src/include/lwip/snmp_msg.h` | Header acessado pelo compilador |
| `lwip/src/include/lwip/snmp_structs.h` | `lwip/src/include/lwip/snmp_structs.h` | Header acessado pelo compilador |
| `lwip/src/include/lwip/sockets.h` | `lwip/src/include/lwip/sockets.h` | Header acessado pelo compilador |
| `lwip/src/include/lwip/stats.h` | `lwip/src/include/lwip/stats.h` | Header acessado pelo compilador |
| `lwip/src/include/lwip/sys.h` | `lwip/src/include/lwip/sys.h` | Header acessado pelo compilador |
| `lwip/src/include/lwip/tcp.h` | `lwip/src/include/lwip/tcp.h` | Header acessado pelo compilador |
| `lwip/src/include/lwip/tcp_impl.h` | `lwip/src/include/lwip/tcp_impl.h` | Header acessado pelo compilador |
| `lwip/src/include/lwip/tcpip.h` | `lwip/src/include/lwip/tcpip.h` | Header acessado pelo compilador |
| `lwip/src/include/lwip/timers.h` | `lwip/src/include/lwip/timers.h` | Header acessado pelo compilador |
| `lwip/src/include/lwip/udp.h` | `lwip/src/include/lwip/udp.h` | Header acessado pelo compilador |
| `lwip/src/include/netif/etharp.h` | `lwip/src/include/netif/etharp.h` | Header acessado pelo compilador |
| `lwip/src/include/netif/ppp_oe.h` | `lwip/src/include/netif/ppp_oe.h` | Header acessado pelo compilador |
| `lwip/src/netif/etharp.c` | `lwip/src/netif/etharp.c` | C incluido por outro fonte |
| `minimo/COPYING.GPL3` | `docs/COPYING.GPL3` | Auxiliar ou licenca preservada |
| `minimo/COPYING.RUNTIME` | `docs/COPYING.RUNTIME` | Auxiliar ou licenca preservada |
| `minimo/LICENCAS.txt` | `docs/LICENCAS.txt` | Auxiliar ou licenca preservada |
| `minimo/Makefile` | `Makefile` | Makefile com caminhos adaptados |
| `minimo/ORIGEM.txt` | `docs/ORIGEM.txt` | Auxiliar ou licenca preservada |
| `minimo/cpswif_min.c` | `cpswif_min.c` | C incluido por outro fonte |
| `minimo/include/lwipopts.h` | `include/lwipopts.h` | Header acessado pelo compilador |
| `minimo/linker.ld` | `linker.ld` | Script de link |
| `minimo/main.c` | `main.c` | Unidade compilada |
| `minimo/mdio_min.c` | `mdio_min.c` | Unidade compilada |
| `minimo/mdio_min.h` | `mdio_min.h` | Header acessado pelo compilador |
| `minimo/net_stack.c` | `net_stack.c` | Unidade compilada |
| `minimo/network.h` | `network.h` | Header acessado pelo compilador |
| `minimo/phy_min.c` | `phy_min.c` | Unidade compilada |
| `minimo/phy_min.h` | `phy_min.h` | Header acessado pelo compilador |
| `minimo/platform.c` | `platform.c` | Unidade compilada |
| `minimo/platform.h` | `platform.h` | Header acessado pelo compilador |
| `minimo/runtime.c` | `runtime.c` | Unidade compilada |
| `minimo/startup.S` | `startup.S` | Unidade compilada |
| `minimo/testar_udp.py` | `tools/testar_udp.py` | Auxiliar ou licenca preservada |
| `mmc_lib/include/soc_AM335x.h` | `soc/soc_AM335x.h` | Header acessado pelo compilador |
