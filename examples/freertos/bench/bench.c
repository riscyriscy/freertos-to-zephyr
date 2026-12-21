/* Kernel call costs on FreeRTOS V11.3.3, counted in cycles of the 25 MHz clock of the machine mps2-an386
 * (CMSDK Timer0). The same measurements are in examples/bench for Zephyr. */
#include <stdio.h>
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
#include "platform.h"

#define N 1000

#define NVIC_ISER0 (*(volatile uint32_t *)0xE000E100u)
#define NVIC_ISPR0 (*(volatile uint32_t *)0xE000E200u)
#define NVIC_IPR0  (*(volatile uint8_t  *)(0xE000E400u + 30u))

static SemaphoreHandle_t bin, mtx, wake_sem, isr_sem;
static QueueHandle_t q;
static volatile uint32_t t_start, t_end;

static void report(const char *what, uint32_t total, uint32_t base, uint32_t n)
{
    uint32_t x10 = (total - base) * 10u / n;
    printf("%-34s %4lu.%lu\n", what, x10 / 10u, x10 % 10u);
}

void IRQ30_Handler(void)
{
    BaseType_t woken = pdFALSE;
    xSemaphoreGiveFromISR(isr_sem, &woken);
    portYIELD_FROM_ISR(woken);
}

static void high_task(void *arg)             /* wakes when main gives wake_sem, records the time */
{
    (void)arg;
    for (;;) {
        xSemaphoreTake(wake_sem, portMAX_DELAY);
        t_end = cycles();
    }
}

static void isr_task(void *arg)
{
    (void)arg;
    for (;;) {
        xSemaphoreTake(isr_sem, portMAX_DELAY);
        t_end = cycles();
    }
}

static void peer(void *arg)                  /* same priority as main task: answers every yield */
{
    (void)arg;
    for (;;) { taskYIELD(); }
}

static void bench_task(void *arg)
{
    (void)arg;
    uint32_t t0, t1, base, v = 0, w;

    t0 = cycles();
    for (int i = 0; i < N; i++) { __asm__ volatile("" ::: "memory"); }
    t1 = cycles();
    base = t1 - t0;
    printf("calibration: empty loop of %d is %lu cycles\n", N, base);

    t0 = cycles();
    for (int i = 0; i < N; i++) { xSemaphoreGive(bin); xSemaphoreTake(bin, 0); }
    t1 = cycles();
    report("semaphore give + take", t1 - t0, base, N);

    t0 = cycles();
    for (int i = 0; i < N; i++) { xSemaphoreTake(mtx, 0); xSemaphoreGive(mtx); }
    t1 = cycles();
    report("mutex lock + unlock", t1 - t0, base, N);

    t0 = cycles();
    for (int i = 0; i < N; i++) { xQueueSend(q, &v, 0); xQueueReceive(q, &w, 0); }
    t1 = cycles();
    report("queue put + get, 4 bytes", t1 - t0, base, N);

    t0 = cycles();
    for (int i = 0; i < N; i++) { taskYIELD(); }
    t1 = cycles();
    report("task switch by yield (each way)", t1 - t0, base, 2u * N);

    uint32_t sum = 0;
    for (int i = 0; i < N; i++) {
        t_start = cycles();
        xSemaphoreGive(wake_sem);
        sum += t_end - t_start;
    }
    report("give to a waiting higher task", sum, 0, N);

    sum = 0;
    for (int i = 0; i < N; i++) {
        t_start = cycles();
        NVIC_ISPR0 = 1u << 30;
        __asm__ volatile("dsb; isb");
        sum += t_end - t_start;
    }
    report("interrupt to task running", sum, 0, N);
    platform_exit(0);
}

int main(void)
{
    platform_init();
    setvbuf(stdout, NULL, _IONBF, 0);
    bin = xSemaphoreCreateBinary();
    mtx = xSemaphoreCreateMutex();
    wake_sem = xSemaphoreCreateBinary();
    isr_sem = xSemaphoreCreateBinary();
    q = xQueueCreate(4, sizeof(uint32_t));
    NVIC_IPR0 = 5u << 5;
    NVIC_ISER0 = 1u << 30;
    xTaskCreate(high_task, "high", 256, NULL, 4, NULL);
    xTaskCreate(isr_task, "isr", 256, NULL, 4, NULL);
    xTaskCreate(peer, "peer", 256, NULL, 2, NULL);
    xTaskCreate(bench_task, "bench", 512, NULL, 2, NULL);
    vTaskStartScheduler();
    return 0;
}
