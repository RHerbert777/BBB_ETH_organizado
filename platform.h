#ifndef MINIMAL_PLATFORM_H
#define MINIMAL_PLATFORM_H
#include <stdint.h>
extern volatile uint32_t net_stage;
void serial_puts(const char *s);
void serial_hex(uint32_t n);
void ConsolePrintf(char *fmt, ...);
void platform_init(void);
uint32_t millis(void);
void tim_delay(uint32_t ms);
void fault_report(uint32_t kind, uint32_t pc, uint32_t status, uint32_t address);
#endif
