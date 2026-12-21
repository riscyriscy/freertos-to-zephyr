/* Thread creation, ISR signalling, events, spinlock and stack headroom: the kernel calls of a FreeRTOS
 * application in Zephyr form. The interrupt is raised in software on an unused interrupt line. */
#include <zephyr/kernel.h>
#include <zephyr/irq.h>
#include <cmsis_core.h>

#define TEST_IRQ 30

/* ---- thread with explicit stack (xTaskCreateStatic) ---- */
#define WORKER_STACK_SIZE 1024
#define WORKER_PRIO       4          /* lower number = higher priority */

K_THREAD_STACK_DEFINE(worker_stack, WORKER_STACK_SIZE);
static struct k_thread worker_thread;

/* ---- ISR to thread signalling ---- */
K_SEM_DEFINE(rx_sem, 0, 1);          /* initial count 0, limit 1: a binary semaphore */

#define EVT_RX_DONE BIT(0)
#define EVT_TX_DONE BIT(1)
K_EVENT_DEFINE(io_events);           /* needs CONFIG_EVENTS=y */

static struct k_spinlock stats_lock;
static uint32_t rx_count;

static void rx_isr(const void *arg)  /* called from an interrupt handler */
{
    ARG_UNUSED(arg);
    k_spinlock_key_t key = k_spin_lock(&stats_lock);   /* taskENTER_CRITICAL_FROM_ISR */
    rx_count++;
    k_spin_unlock(&stats_lock, key);

    k_sem_give(&rx_sem);             /* no FromISR variant, no portYIELD_FROM_ISR */
    k_event_post(&io_events, EVT_RX_DONE);
}

static void worker_entry(void *p1, void *p2, void *p3)
{
    ARG_UNUSED(p1); ARG_UNUSED(p2); ARG_UNUSED(p3);

    while (true) {
        if (k_sem_take(&rx_sem, K_MSEC(500)) != 0) {   /* -EAGAIN on timeout */
            printk("worker: no interrupt within 500 ms\n");
            continue;
        }
        uint32_t ev;
        if (rx_count == 1) {
            /* reset = true clears the event bits when the call starts, not when it returns:
             * the bit that the ISR just posted is gone before it is read */
            ev = k_event_wait(&io_events, EVT_RX_DONE | EVT_TX_DONE, true, K_NO_WAIT);
        } else {
            /* xEventGroupWaitBits with clearOnExit: read the bits, then clear the ones that were read */
            ev = k_event_wait(&io_events, EVT_RX_DONE | EVT_TX_DONE, false, K_NO_WAIT);
            k_event_clear(&io_events, ev);
        }
        printk("worker: interrupt %u, events 0x%x, thread priority %d\n",
               rx_count, ev, k_thread_priority_get(k_current_get()));
    }
}

int main(void)
{
    IRQ_CONNECT(TEST_IRQ, 2, rx_isr, NULL, 0);
    irq_enable(TEST_IRQ);

    k_tid_t tid = k_thread_create(&worker_thread, worker_stack,
                                  K_THREAD_STACK_SIZEOF(worker_stack),
                                  worker_entry, NULL, NULL, NULL,
                                  WORKER_PRIO, 0, K_NO_WAIT);
    k_thread_name_set(tid, "worker");

    printk("main thread priority %d, system workqueue priority %d\n",
           k_thread_priority_get(k_current_get()),
           k_thread_priority_get(k_work_queue_thread_get(&k_sys_work_q)));

    k_msleep(100);
    for (int i = 0; i < 3; i++) {
        NVIC_SetPendingIRQ(TEST_IRQ);          /* the "receive" interrupt */
        k_msleep(100);
    }
    k_msleep(600);                             /* long enough for the 500 ms timeout */

    size_t unused;
    if (k_thread_stack_space_get(tid, &unused) == 0) {   /* uxTaskGetStackHighWaterMark */
        printk("worker stack headroom: %zu of %d bytes\n", unused, WORKER_STACK_SIZE);
    }
    return 0;
}
