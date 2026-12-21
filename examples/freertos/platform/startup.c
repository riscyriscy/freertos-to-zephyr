#include <stdint.h>

extern uint32_t _estack, _sidata, _sdata, _edata, _sbss, _ebss;
extern int main(void);
void IRQ30_Handler(void) __attribute__((weak, alias("Default_Handler")));
extern void vPortSVCHandler(void), xPortPendSVHandler(void), xPortSysTickHandler(void);

void Default_Handler(void) { for (;;) { } }

void Reset_Handler(void)
{
    uint32_t *s = &_sidata, *d = &_sdata;
    while (d < &_edata) { *d++ = *s++; }
    for (d = &_sbss; d < &_ebss; d++) { *d = 0; }
    main();
    for (;;) { }
}

__attribute__((section(".isr_vector"), used))
void (*const vectors[16 + 32])(void) = {
    (void (*)(void))&_estack, Reset_Handler,
    Default_Handler, Default_Handler,                /* NMI, HardFault */
    Default_Handler, Default_Handler, Default_Handler, /* MemManage, BusFault, UsageFault */
    0, 0, 0, 0,
    vPortSVCHandler, Default_Handler, 0,
    xPortPendSVHandler, xPortSysTickHandler,
    [16 + 30] = IRQ30_Handler,
};
