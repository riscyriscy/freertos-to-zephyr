/* Kernel call costs on Zephyr, counted in cycles of the 25 MHz clock of the machine mps2/an386
 * (CMSDK Timer0). The same measurements are in examples/freertos/bench for FreeRTOS. */
#include <zephyr/kernel.h>
#include <zephyr/irq.h>
#include <cmsis_core.h>

#define N 1000
#define TEST_IRQ 30         /* an interrupt line that no peripheral of the board drives */
#define TIMER0_CTRL (*(volatile uint32_t *)0x40000000u)
#define TIMER0_VAL  (*(volatile uint32_t *)0x40000004u)
#define TIMER0_RLD  (*(volatile uint32_t *)0x40000008u)

static inline uint32_t cycles(void) { return 0xFFFFFFFFu - TIMER0_VAL; }

K_SEM_DEFINE(bin, 0, 1);
K_MUTEX_DEFINE(mtx);
K_SEM_DEFINE(wake_sem, 0, 1);
K_SEM_DEFINE(isr_sem, 0, 1);
K_MSGQ_DEFINE(q, sizeof(uint32_t), 4, 4);
static volatile uint32_t t_start, t_end;

static void report(const char *what, uint32_t total, uint32_t base, uint32_t n)
{
    uint32_t x10 = (total - base) * 10u / n;
    printk("%-34s %4u.%u\n", what, x10 / 10u, x10 % 10u);
}

static void isr(const void *arg)
{
    ARG_UNUSED(arg);
    k_sem_give(&isr_sem);                 /* no FromISR variant, no yield call */
}

static void high_entry(void *a, void *b, void *c)
{
    ARG_UNUSED(a); ARG_UNUSED(b); ARG_UNUSED(c);
    for (;;) {
        k_sem_take(&wake_sem, K_FOREVER);
        t_end = cycles();
    }
}

static void isr_entry(void *a, void *b, void *c)
{
    ARG_UNUSED(a); ARG_UNUSED(b); ARG_UNUSED(c);
    for (;;) {
        k_sem_take(&isr_sem, K_FOREVER);
        t_end = cycles();
    }
}

static void peer_entry(void *a, void *b, void *c)
{
    ARG_UNUSED(a); ARG_UNUSED(b); ARG_UNUSED(c);
    for (;;) { k_yield(); }
}

K_THREAD_DEFINE(high_tid, 1024, high_entry, NULL, NULL, NULL, 1, 0, 0);
K_THREAD_DEFINE(isr_tid, 1024, isr_entry, NULL, NULL, NULL, 1, 0, 0);
K_THREAD_DEFINE(peer_tid, 1024, peer_entry, NULL, NULL, NULL, 5, 0, 0);

static void bench_entry(void *a, void *b, void *c)
{
    ARG_UNUSED(a); ARG_UNUSED(b); ARG_UNUSED(c);
    uint32_t t0, t1, base, v = 0, w;

    t0 = cycles();
    for (int i = 0; i < N; i++) { __asm__ volatile("" ::: "memory"); }
    t1 = cycles();
    base = t1 - t0;
    printk("calibration: empty loop of %d is %u cycles\n", N, base);

    t0 = cycles();
    for (int i = 0; i < N; i++) { k_sem_give(&bin); k_sem_take(&bin, K_NO_WAIT); }
    t1 = cycles();
    report("semaphore give + take", t1 - t0, base, N);

    t0 = cycles();
    for (int i = 0; i < N; i++) { k_mutex_lock(&mtx, K_NO_WAIT); k_mutex_unlock(&mtx); }
    t1 = cycles();
    report("mutex lock + unlock", t1 - t0, base, N);

    t0 = cycles();
    for (int i = 0; i < N; i++) { k_msgq_put(&q, &v, K_NO_WAIT); k_msgq_get(&q, &w, K_NO_WAIT); }
    t1 = cycles();
    report("queue put + get, 4 bytes", t1 - t0, base, N);

    t0 = cycles();
    for (int i = 0; i < N; i++) { k_yield(); }
    t1 = cycles();
    report("task switch by yield (each way)", t1 - t0, base, 2u * N);

    uint32_t sum = 0;
    for (int i = 0; i < N; i++) {
        t_start = cycles();
        k_sem_give(&wake_sem);
        sum += t_end - t_start;
    }
    report("give to a waiting higher task", sum, 0, N);

    sum = 0;
    for (int i = 0; i < N; i++) {
        t_start = cycles();
        NVIC_SetPendingIRQ(TEST_IRQ);
        __DSB(); __ISB();
        sum += t_end - t_start;
    }
    report("interrupt to task running", sum, 0, N);
}
K_THREAD_DEFINE(bench_tid, 2048, bench_entry, NULL, NULL, NULL, 5, 0, 1000);

int main(void)
{
    TIMER0_RLD = 0xFFFFFFFFu;
    TIMER0_CTRL = 1u;
    IRQ_CONNECT(TEST_IRQ, 2, isr, NULL, 0);
    irq_enable(TEST_IRQ);
    return 0;
}
