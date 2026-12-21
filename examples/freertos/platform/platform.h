#pragma once
#include <stdint.h>

void platform_init(void);
void platform_exit(int status);          /* ends the QEMU run through semihosting */
uint32_t cycles(void);                   /* 25 MHz free-running counter (CMSDK Timer0), counts up */
