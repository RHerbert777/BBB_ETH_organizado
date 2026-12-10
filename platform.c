#include <stdint.h>
#include "platform.h"
#define REG(address) (*(volatile uint32_t *)(uintptr_t)(address))
#define UART0 0x44e09000U
#define TIMER7 0x4804a000U
static uint32_t last_ticks, remainder_ticks, milliseconds;
extern uint32_t boot_sctlr_before;

static void serial_char(unsigned char c)
{
    while ((REG(UART0 + 0x14) & 0x20U) == 0U) {}
    REG(UART0) = c;
}
void serial_puts(const char *s)
{
    if (s == 0) s = "(null)";
    while (*s) serial_char((unsigned char)*s++);
}
void serial_hex(uint32_t n)
{
    int shift;
    for (shift = 28; shift >= 0; shift -= 4) {
        uint32_t digit = (n >> shift) & 15U;
        serial_char((unsigned char)(digit < 10 ? '0' + digit : 'a' + digit - 10));
    }
}
static int wait_clear(uint32_t address, uint32_t mask)
{
    uint32_t tries = 10000000U;
    while ((REG(address) & mask) != 0U) {
        if (--tries == 0U) return -1;
    }
    return 0;
}
static void require_clear(uint32_t address, uint32_t mask)
{
    if (wait_clear(address, mask) != 0) {
        serial_puts("TIMEOUT registrador=0x"); serial_hex(address);
        serial_puts(" valor=0x"); serial_hex(REG(address)); serial_puts("\r\n");
        for (;;) {}
    }
}
void platform_init(void)
{
    uint32_t sctlr;
    __asm__ volatile("mrc p15, 0, %0, c1, c0, 0" : "=r"(sctlr));
    serial_puts("SCTLR entrada=0x"); serial_hex(boot_sctlr_before);
    serial_puts(" apos startup=0x"); serial_hex(sctlr); serial_puts("\r\n");
    if ((sctlr & ((1U << 0) | (1U << 2) | (1U << 12))) != 0U) {
        serial_puts("PARE: startup nao desativou MMU/caches. SCTLR=0x");
        serial_hex(sctlr); serial_puts("\r\n");
        for (;;) {}
    }
    /* Stop watchdog, with posted-write completion checks. */
    require_clear(0x44e35034U, 0x10U);
    REG(0x44e35048U) = 0xaaaaU;
    require_clear(0x44e35034U, 0x10U);
    REG(0x44e35048U) = 0x5555U;
    require_clear(0x44e35034U, 0x10U);

    /* Timer7 at CLK_M_OSC (24 MHz on BBB), free running, no IRQ. */
    REG(0x44e00504U) = 1U;
    REG(0x44e0007cU) = 2U;
    require_clear(0x44e0007cU, 0x30000U);
    require_clear(TIMER7 + 0x48U, 1U);
    REG(TIMER7 + 0x38U) = 0;
    require_clear(TIMER7 + 0x48U, 1U);
    REG(TIMER7 + 0x40U) = 0;
    require_clear(TIMER7 + 0x48U, 4U);
    REG(TIMER7 + 0x3cU) = 0;
    require_clear(TIMER7 + 0x48U, 2U);
    REG(TIMER7 + 0x38U) = 3U;
    require_clear(TIMER7 + 0x48U, 1U);
    last_ticks = REG(TIMER7 + 0x3cU);
    serial_puts("Watchdog parado; timer pronto; MMU/caches desligados.\r\n");
}
uint32_t millis(void)
{
    uint32_t now = REG(TIMER7 + 0x3cU);
    uint32_t ticks = now - last_ticks;
    last_ticks = now;
    remainder_ticks += ticks;
    milliseconds += remainder_ticks / 24000U;
    remainder_ticks %= 24000U;
    return milliseconds;
}
void tim_delay(uint32_t ms)
{
    uint32_t start = millis();
    while ((uint32_t)(millis() - start) < ms) {}
}
void fault_report(uint32_t kind, uint32_t pc, uint32_t status, uint32_t address)
{
    __asm__ volatile("cpsid if" ::: "memory");
    serial_puts("\r\nFAULT tipo="); serial_hex(kind);
    serial_puts(" PC=0x"); serial_hex(pc);
    serial_puts(" STATUS=0x"); serial_hex(status);
    serial_puts(" ADDR=0x"); serial_hex(address);
    serial_puts(" STAGE=0x"); serial_hex(net_stage);
    serial_puts("\r\n1=data abort, 2=prefetch abort, 3=undefined. Execucao parada.\r\n");
    for (;;) {}
}
