#ifndef MINIMAL_MDIO_H
#define MINIMAL_MDIO_H
unsigned int MDIOPhyRegRead(unsigned int base, unsigned int address,
                           unsigned int reg, volatile unsigned short *value);
unsigned int MDIOPhyAliveStatusGet(unsigned int base);
unsigned int MDIOPhyLinkStatusGet(unsigned int base);
unsigned int minimal_mdio_write(unsigned int base, unsigned int address,
                                unsigned int reg, unsigned short value);
#endif
