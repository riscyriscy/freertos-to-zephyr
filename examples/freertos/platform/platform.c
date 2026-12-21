#include <stdio.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include "platform.h"

#define UART0_DATA  (*(volatile uint32_t *)0x40004000u)
#define UART0_CTRL  (*(volatile uint32_t *)0x40004008u)
#define UART0_BAUD  (*(volatile uint32_t *)0x40004010u)
#define TIMER0_CTRL (*(volatile uint32_t *)0x40000000u)
#define TIMER0_VAL  (*(volatile uint32_t *)0x40000004u)
#define TIMER0_RLD  (*(volatile uint32_t *)0x40000008u)

void platform_init(void)
{
    UART0_BAUD = 25000000u / 115200u;
    UART0_CTRL = 1u;                      /* transmit enable */
    TIMER0_RLD = 0xFFFFFFFFu;
    TIMER0_CTRL = 1u;                     /* enable, counts down from the reload value */
}

uint32_t cycles(void) { return 0xFFFFFFFFu - TIMER0_VAL; }

int _write(int fd, const char *buf, int len)
{
    (void)fd;
    for (int i = 0; i < len; i++) { UART0_DATA = (uint32_t)buf[i]; }
    return len;
}

void platform_exit(int status)
{
    /* semihosting SYS_EXIT_EXTENDED (0x20): reason ADP_Stopped_ApplicationExit, then the status */
    static uint32_t block[2];
    block[0] = 0x20026u;
    block[1] = (uint32_t)status;
    register uint32_t op __asm__("r0") = 0x20u;
    register uint32_t *arg __asm__("r1") = block;
    __asm__ volatile("bkpt 0xAB" : : "r"(op), "r"(arg) : "memory");
    for (;;) { }
}

void vAssertCalled(const char *file, int line) { printf("assert %s:%d\n", file, line); platform_exit(1); }
void vApplicationStackOverflowHook(void *task, char *name) { (void)task; printf("stack overflow in %s\n", name); platform_exit(1); }
