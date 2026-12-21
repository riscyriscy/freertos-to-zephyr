/* Delayable work and a dedicated work queue: a periodic job that restarts itself (the pattern of a
 * FreeRTOS software timer with auto-reload that does real work), and a debounce that restarts its delay on
 * every event. Time is the kernel clock in milliseconds. */
#include <zephyr/kernel.h>

#define PERIOD_MS 100

K_THREAD_STACK_DEFINE(slow_stack, 1024);
static struct k_work_q slow_q;            /* a queue of its own, below the consumer threads */

static struct k_work_delayable periodic;
static struct k_work_delayable debounce;
static int runs;

static void periodic_fn(struct k_work *w)
{
    struct k_work_delayable *d = k_work_delayable_from_work(w);

    printk("periodic %d at %u ms in thread %s, priority %d\n", ++runs, k_uptime_get_32(),
           k_thread_name_get(k_current_get()), k_thread_priority_get(k_current_get()));
    if (runs < 4) {
        k_work_reschedule_for_queue(&slow_q, d, K_MSEC(PERIOD_MS));   /* run again in 100 ms */
    }
}

static void debounce_fn(struct k_work *w)
{
    ARG_UNUSED(w);
    printk("debounce fired at %u ms, once for all the events\n", k_uptime_get_32());
}

int main(void)
{
    k_work_queue_init(&slow_q);
    k_work_queue_start(&slow_q, slow_stack, K_THREAD_STACK_SIZEOF(slow_stack), 10, NULL);
    k_thread_name_set(&slow_q.thread, "slow_q");

    k_work_init_delayable(&periodic, periodic_fn);
    k_work_init_delayable(&debounce, debounce_fn);

    printk("start at %u ms\n", k_uptime_get_32());
    k_work_schedule_for_queue(&slow_q, &periodic, K_MSEC(PERIOD_MS));

    /* three events 20 ms apart; each one restarts an 80 ms delay */
    for (int i = 0; i < 3; i++) {
        printk("event %d at %u ms\n", i + 1, k_uptime_get_32());
        k_work_reschedule(&debounce, K_MSEC(80));       /* system work queue */
        k_msleep(20);
    }
    k_msleep(450);

    /* k_work_schedule leaves a pending item alone, k_work_reschedule restarts it */
    k_work_schedule(&debounce, K_MSEC(200));
    int a = (int)k_ticks_to_ms_floor32(k_work_delayable_remaining_get(&debounce));  /* returns ticks */
    k_msleep(100);
    k_work_schedule(&debounce, K_MSEC(200));
    int b = (int)k_ticks_to_ms_floor32(k_work_delayable_remaining_get(&debounce));
    k_work_reschedule(&debounce, K_MSEC(200));
    int c = (int)k_ticks_to_ms_floor32(k_work_delayable_remaining_get(&debounce));
    printk("remaining after schedule %d ms, after a second schedule %d ms, after reschedule %d ms\n",
           a, b, c);

    struct k_work_sync sync;
    bool was_pending = k_work_cancel_delayable_sync(&debounce, &sync);
    printk("cancel while pending returned %d, remaining now %d ms\n", was_pending,
           (int)k_ticks_to_ms_floor32(k_work_delayable_remaining_get(&debounce)));
    return 0;
}
