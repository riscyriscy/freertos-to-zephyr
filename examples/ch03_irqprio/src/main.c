/* Interrupt priorities on a Cortex-M: nesting, a direct interrupt, and a zero-latency interrupt that
 * irq_lock() does not mask. Each interrupt is raised in software on an unused line. The handlers only
 * record a marker, and main prints the record afterwards, because a zero-latency handler may not call
 * the kernel or printk. */
#include <zephyr/kernel.h>
#include <zephyr/irq.h>
#include <cmsis_core.h>

#define IRQ_LOW    28      /* normal interrupt, priority 5 */
#define IRQ_HIGH   29      /* normal interrupt, priority 2 */
#define IRQ_DIRECT 30      /* direct interrupt, priority 3 */
#define IRQ_ZLI    31      /* zero-latency interrupt */

static volatile const char *record[12];
static volatile int n_rec;
static void mark(const char *s) { record[n_rec++] = s; }

K_SEM_DEFINE(direct_sem, 0, 1);

static void low_isr(const void *arg)
{
    ARG_UNUSED(arg);
    mark("low isr starts");
    NVIC_SetPendingIRQ(IRQ_HIGH);      /* a higher priority line preempts this handler at once */
    mark("low isr ends");
}

static void high_isr(const void *arg)
{
    ARG_UNUSED(arg);
    mark("high isr runs");
}

ISR_DIRECT_DECLARE(direct_isr)
{
    mark("direct isr runs");
    k_sem_give(&direct_sem);           /* allowed in a direct interrupt */
    return 1;                          /* ask for a reschedule on the way out */
}

ISR_DIRECT_DECLARE(zli_isr)
{
    mark("zero-latency isr runs");     /* no kernel call, no printk */
    return 0;
}

static void dump(const char *title)
{
    printk("%s\n", title);
    for (int i = 0; i < n_rec; i++) {
        printk("  %d %s\n", i + 1, record[i]);
    }
    n_rec = 0;
}

int main(void)
{
    IRQ_CONNECT(IRQ_LOW, 5, low_isr, NULL, 0);
    IRQ_CONNECT(IRQ_HIGH, 2, high_isr, NULL, 0);
    IRQ_DIRECT_CONNECT(IRQ_DIRECT, 3, direct_isr, 0);
    IRQ_DIRECT_CONNECT(IRQ_ZLI, 0, zli_isr, IRQ_ZERO_LATENCY);
    irq_enable(IRQ_LOW);
    irq_enable(IRQ_HIGH);
    irq_enable(IRQ_DIRECT);
    irq_enable(IRQ_ZLI);

    /* 1. Nesting: the handler of priority 5 pends a line of priority 2 */
    NVIC_SetPendingIRQ(IRQ_LOW);
    k_busy_wait(1000);
    dump("nesting");

    /* 2. Direct interrupt that gives a semaphore, taken by this thread */
    NVIC_SetPendingIRQ(IRQ_DIRECT);
    int rc = k_sem_take(&direct_sem, K_MSEC(10));
    mark(rc == 0 ? "main took the semaphore" : "main timed out");
    dump("direct");

    /* 3. irq_lock(): the normal line waits for irq_unlock(),
     *    the zero-latency line does not */
    unsigned int key = irq_lock();
    NVIC_SetPendingIRQ(IRQ_LOW);
    NVIC_SetPendingIRQ(IRQ_ZLI);
    mark("main holds the lock, both lines pended");
    irq_unlock(key);
    mark("main released the lock");
    k_busy_wait(1000);
    dump("locked");

    printk("priorities in the NVIC: low %u, high %u, direct %u, zero-latency %u\n",
           NVIC_GetPriority(IRQ_LOW), NVIC_GetPriority(IRQ_HIGH),
           NVIC_GetPriority(IRQ_DIRECT), NVIC_GetPriority(IRQ_ZLI));
    return 0;
}
