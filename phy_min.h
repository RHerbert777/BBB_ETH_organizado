#ifndef MINIMAL_PHY_H
#define MINIMAL_PHY_H
struct minimal_phy_state {
    unsigned int address, id, speed, full_duplex;
};
/* 0=ready; -1=no PHY; -2=ambiguous; -3=no link; -4=MDIO;
   -5=link present but speed/duplex could not be resolved. */
int minimal_phy_init(unsigned int mdio_base, unsigned int preferred_address,
                     struct minimal_phy_state *state);
unsigned int minimal_phy_link_status(unsigned int base, unsigned int address);
#endif
