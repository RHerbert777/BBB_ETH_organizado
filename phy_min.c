/* Clause 22, 10/100 MII handoff. No gigabit registers or unconditional restart.
   LAN8710A register 31: Microchip DS00002164B, section 4.2.14.
   https://ww1.microchip.com/downloads/en/DeviceDoc/00002164B.pdf */
#include <stdint.h>
#include "platform.h"
#include "mdio_min.h"
#include "phy_min.h"

#define BMCR 0U
#define BMSR 1U
#define ID1 2U
#define ID2 3U
#define ANAR 4U
#define LPA 5U
#define RESET 0x8000U
#define AN_ENABLE 0x1000U
#define AN_RESTART 0x0200U
#define AN_DONE 0x0020U
#define LINK_UP 0x0004U

static int read_reg(unsigned int base, unsigned int address, unsigned int reg,
                    unsigned short *value)
{
    *value = 0xffffU;
    return MDIOPhyRegRead(base, address, reg, value) != 0;
}
static int read_status(unsigned int base, unsigned int address,
                       unsigned short *status)
{
    /* BMSR link status is latched low: read twice for current state. */
    return read_reg(base, address, BMSR, status)
        && read_reg(base, address, BMSR, status);
}
unsigned int minimal_phy_link_status(unsigned int base, unsigned int address)
{
    unsigned short status;
    return read_status(base, address, &status) && (status & LINK_UP) != 0;
}
static void dump_registers(unsigned int base, unsigned int address)
{
    const unsigned int regs[] = {BMCR, BMSR, ANAR, LPA};
    const char *names[] = {"BMCR", "BMSR", "ANAR", "LPA"};
    unsigned int i;
    for (i = 0; i < 4; ++i) {
        unsigned short value;
        int ok = regs[i] == BMSR ? read_status(base, address, &value)
                                : read_reg(base, address, regs[i], &value);
        ConsolePrintf("PHY %s=0x%x ACK=%u\r\n", names[i], (unsigned int)value,
                      (unsigned int)ok);
    }
}
static int discover(unsigned int base, unsigned int preferred,
                     struct minimal_phy_state *state)
{
    unsigned int address, count = 0, first_address = 0, first_id = 0;
    unsigned int preferred_id = 0;
    for (address = 0; address < 32; ++address) {
        unsigned short hi, lo;
        unsigned int id;
        if (!read_reg(base, address, ID1, &hi)
            || !read_reg(base, address, ID2, &lo)) continue;
        id = ((unsigned int)hi << 16) | lo;
        if (id == 0 || id == 0xffffffffU) continue;
        ConsolePrintf("PHY encontrado: endereco=%u ID=0x%x\r\n", address, id);
        if (count++ == 0) { first_address = address; first_id = id; }
        if (address == preferred) preferred_id = id;
    }
    if (preferred_id != 0) { state->address = preferred; state->id = preferred_id; }
    else if (count == 1) { state->address = first_address; state->id = first_id; }
    else {
        serial_puts(count == 0 ? "PHY ERRO: nenhum ID com ACK no MDIO.\r\n"
                              : "PHY ERRO: varios PHYs; endereco ambiguo.\r\n");
        return count == 0 ? -1 : -2;
    }
    return 0;
}
static int resolve_mode(unsigned int base, struct minimal_phy_state *state,
                         unsigned short control, unsigned short status)
{
    unsigned short special, advertisement, partner;
    unsigned int common;
    if ((control & (RESET | 0x4000U | 0x0800U | 0x0400U)) != 0) return 0;
    if (!(status & LINK_UP)) return 0;
    if ((state->id & 0xfffffff0U) == 0x0007c0f0U
        && read_reg(base, state->address, 31, &special)) {
        switch ((special >> 2) & 7U) {
        case 1: state->speed = 10; state->full_duplex = 0; return 1;
        case 5: state->speed = 10; state->full_duplex = 1; return 1;
        case 2: state->speed = 100; state->full_duplex = 0; return 1;
        case 6: state->speed = 100; state->full_duplex = 1; return 1;
        default: break;
        }
    }
    if (!(control & AN_ENABLE)) {
        if (control & 0x0040U) return 0; /* no gigabit MII on this BBB port */
        state->speed = control & 0x2000U ? 100 : 10;
        state->full_duplex = (control & 0x0100U) != 0;
        return 1;
    }
    if (!(status & AN_DONE)
        || !read_reg(base, state->address, ANAR, &advertisement)
        || !read_reg(base, state->address, LPA, &partner)) return 0;
    common = advertisement & partner;
    if (common & 0x100U) { state->speed = 100; state->full_duplex = 1; }
    else if (common & 0x080U) { state->speed = 100; state->full_duplex = 0; }
    else if (common & 0x040U) { state->speed = 10; state->full_duplex = 1; }
    else if (common & 0x020U) { state->speed = 10; state->full_duplex = 0; }
    else return 0;
    return 1;
}
static void report_mode(const struct minimal_phy_state *state)
{
    ConsolePrintf("PHY LINK UP: endereco=%u velocidade=%u Mbps duplex=%s\r\n",
                  state->address, state->speed, state->full_duplex ? "full" : "half");
}
int minimal_phy_init(unsigned int base, unsigned int preferred,
                     struct minimal_phy_state *state)
{
    unsigned short control, status, advertisement;
    uint32_t start;
    int result;
    state->address = preferred; state->id = 0;
    state->speed = state->full_duplex = 0;
    ConsolePrintf("MDIO ALIVE=0x%x LINK=0x%x\r\n",
                  MDIOPhyAliveStatusGet(base), MDIOPhyLinkStatusGet(base));
    result = discover(base, preferred, state);
    if (result != 0) return result;
    dump_registers(base, state->address);
    if (!read_reg(base, state->address, BMCR, &control)
        || !read_status(base, state->address, &status)) return -4;
    if (resolve_mode(base, state, control, status)) {
        serial_puts("PHY: mantendo link ja estabelecido, sem reiniciar negociacao.\r\n");
        report_mode(state);
        return 0;
    }
    /* Allow a reset already in progress to finish; never reset a live PHY. */
    start = millis();
    while (control & RESET) {
        if ((uint32_t)(millis() - start) >= 500U) {
            serial_puts("PHY ERRO: reset nao terminou em 500 ms.\r\n");
            return -4;
        }
        tim_delay(10);
        if (!read_reg(base, state->address, BMCR, &control)) return -4;
    }
    if (!read_reg(base, state->address, ANAR, &advertisement)) return -4;
    advertisement = (unsigned short)((advertisement & ~0x01ffU) | 0x01e1U);
    /* Keep PHY-specific bits; clear loopback/powerdown/isolate/gigabit. */
    control = (unsigned short)((control & ~(RESET | 0x4000U | 0x0800U | 0x0400U | 0x0040U))
                                | AN_ENABLE | AN_RESTART);
    if (!minimal_mdio_write(base, state->address, ANAR, advertisement)
        || !minimal_mdio_write(base, state->address, BMCR, control)) return -4;
    serial_puts("PHY: aguardando link por ate 10 segundos...\r\n");
    start = millis();
    do {
        tim_delay(10);
        if (!read_reg(base, state->address, BMCR, &control)
            || !read_status(base, state->address, &status)) {
            serial_puts("PHY ERRO: leitura sem ACK durante espera do link.\r\n");
            return -4;
        }
        if (resolve_mode(base, state, control, status)) {
            report_mode(state);
            dump_registers(base, state->address);
            return 0;
        }
    } while ((uint32_t)(millis() - start) < 10000U);
    dump_registers(base, state->address);
    if (status & LINK_UP) {
        serial_puts("PHY ERRO: link presente, mas velocidade/duplex nao resolvidos.\r\n");
        return -5;
    }
    serial_puts("PHY ERRO: link nao subiu em 10 segundos.\r\n");
    return -3;
}
