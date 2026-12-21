/* Priorities, cooperative threads, timer callbacks and periodic delays in Zephyr */
#include <zephyr/kernel.h>

static void report(const char *who)
{
    printk("%-8s priority %3d, in ISR: %d\n", who, k_thread_priority_get(k_current_get()), k_is_in_isr());
}

/* ---- cooperative threads: priority below zero is never preempted by another thread ---- */
static void coop_c(void *a, void *b, void *c)
{
    ARG_UNUSED(a); ARG_UNUSED(b); ARG_UNUSED(c);
    printk("C (-1) starts a busy loop of 40 ms\n");
    k_busy_wait(40000);
    printk("C (-1) ends the loop and sleeps\n");
    k_msleep(100);
}
static void coop_d(void *a, void *b, void *c)          /* more urgent than C, wakes while C runs */
{
    ARG_UNUSED(a); ARG_UNUSED(b); ARG_UNUSED(c);
    printk("D (-3) runs\n");
}
K_THREAD_DEFINE(c_tid, 1024, coop_c, NULL, NULL, NULL, -1, 0, 100);
K_THREAD_DEFINE(d_tid, 1024, coop_d, NULL, NULL, NULL, -3, 0, 120);

/* ---- a preemptible thread of lower urgency than main is preempted when main wakes ---- */
static void low_entry(void *a, void *b, void *c)
{
    ARG_UNUSED(a); ARG_UNUSED(b); ARG_UNUSED(c);
    for (int i = 0; i < 6; i++) {
        printk("low (5) step %d at %lld ms\n", i, k_uptime_get());
        k_busy_wait(40000);
    }
}
K_THREAD_DEFINE(low_tid, 1024, low_entry, NULL, NULL, NULL, 5, 0, 300);

/* ---- timer callback and work item ---- */
static void expiry(struct k_timer *t) { ARG_UNUSED(t); printk("timer expiry: in ISR %d\n", k_is_in_isr()); }
K_TIMER_DEFINE(tmr, expiry, NULL);
static void work_fn(struct k_work *w) { ARG_UNUSED(w); report("work"); }
K_WORK_DEFINE(work, work_fn);

int main(void)
{
    report("main");
    k_timer_start(&tmr, K_MSEC(50), K_NO_WAIT);
    k_msleep(60);
    k_work_submit(&work);
    k_msleep(40);

    k_msleep(320);                      /* low runs from 300 ms; main wakes at 440 ms and preempts it */
    printk("main wakes at %lld ms\n", k_uptime_get());
    k_msleep(150);

    /* periodic loop: k_msleep(100) 20 times against an absolute schedule */
    int64_t t0 = k_uptime_get();
    for (int i = 0; i < 20; i++) { k_msleep(100); }
    int64_t relative = k_uptime_get() - t0;

    t0 = k_uptime_get();
    int64_t next = t0;
    for (int i = 0; i < 20; i++) {
        next += 100;
        k_sleep(K_TIMEOUT_ABS_MS(next));
    }
    int64_t absolute = k_uptime_get() - t0;
    printk("20 periods of 100 ms: k_msleep %lld ms, K_TIMEOUT_ABS_MS %lld ms\n", relative, absolute);
    printk("ticks per second %d\n", CONFIG_SYS_CLOCK_TICKS_PER_SEC);
    return 0;
}
