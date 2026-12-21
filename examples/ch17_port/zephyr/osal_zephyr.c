#include <stdarg.h>
#include <stdio.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/reboot.h>
#include "osal.h"

struct osal_queue { struct k_msgq q; };
struct osal_mutex { struct k_mutex m; };

static k_timeout_t to(uint32_t ms) { return ms == OSAL_FOREVER ? K_FOREVER : K_MSEC(ms); }

osal_queue_t *osal_queue_create(size_t item_size, size_t depth)
{
    osal_queue_t *q = k_malloc(sizeof *q);
    k_msgq_alloc_init(&q->q, item_size, depth);
    return q;
}
bool osal_queue_put(osal_queue_t *q, const void *item, uint32_t ms) { return k_msgq_put(&q->q, item, to(ms)) == 0; }
bool osal_queue_get(osal_queue_t *q, void *item, uint32_t ms) { return k_msgq_get(&q->q, item, to(ms)) == 0; }

osal_mutex_t *osal_mutex_create(void)
{
    osal_mutex_t *m = k_malloc(sizeof *m);
    k_mutex_init(&m->m);
    return m;
}
void osal_mutex_lock(osal_mutex_t *m) { k_mutex_lock(&m->m, K_FOREVER); }
void osal_mutex_unlock(osal_mutex_t *m) { k_mutex_unlock(&m->m); }

/* Two thread slots with static stacks; a level of the application maps to a Zephyr priority below */
#define MAX_THREADS 2
K_THREAD_STACK_ARRAY_DEFINE(stacks, MAX_THREADS, 1024);
static struct k_thread threads[MAX_THREADS];
static int n_threads;
struct thread_start { void (*entry)(void *); void *arg; };
static struct thread_start starts[MAX_THREADS];

static void thread_trampoline(void *p1, void *p2, void *p3)
{
    struct thread_start *ts = p1;
    ARG_UNUSED(p2); ARG_UNUSED(p3);
    ts->entry(ts->arg);
}
void osal_thread_create(const char *name, void (*entry)(void *), void *arg, int level)
{
    int i = n_threads++;
    starts[i].entry = entry;
    starts[i].arg = arg;
    /* higher level = more urgent = lower Zephyr number */
    k_tid_t t = k_thread_create(&threads[i], stacks[i], K_THREAD_STACK_SIZEOF(stacks[i]), thread_trampoline,
                                &starts[i], NULL, NULL, 8 - level, 0, K_NO_WAIT);
    k_thread_name_set(t, name);
}
void osal_sleep_ms(uint32_t ms) { k_msleep(ms); }
uint32_t osal_now_ms(void) { return k_uptime_get_32(); }

/* A k_timer expires in interrupt context. The contract of osal_periodic is a thread, so the expiry
 * function only submits a work item, and the system work queue thread calls the callback. */
static void (*periodic_cb)(void);
static void periodic_work_fn(struct k_work *w) { ARG_UNUSED(w); periodic_cb(); }
static K_WORK_DEFINE(periodic_work, periodic_work_fn);
static void periodic_expiry(struct k_timer *t) { ARG_UNUSED(t); k_work_submit(&periodic_work); }
static K_TIMER_DEFINE(periodic_timer, periodic_expiry, NULL);
void osal_periodic(uint32_t period_ms, void (*callback)(void))
{
    periodic_cb = callback;
    k_timer_start(&periodic_timer, K_MSEC(period_ms), K_MSEC(period_ms));
}

void osal_log(const char *fmt, ...)
{
    uint32_t ms = osal_now_ms();
    va_list ap;
    printf("[%02u:%02u:%02u.%03u] ", ms / 3600000, ms / 60000 % 60, ms / 1000 % 60, ms % 1000);
    va_start(ap, fmt);
    vprintf(fmt, ap);
    va_end(ap);
    printf("\n");
}
void osal_exit(void)
{
    k_msleep(10);
    sys_reboot(SYS_REBOOT_COLD);
}

int main(void)
{
    /* The application task has level 1, the lowest, which is Zephyr priority 7. The main thread
     * starts at priority 0 and would otherwise outrank the consumer at priority 6. */
    k_thread_priority_set(k_current_get(), 8 - 1);
    app_run();
    return 0;
}
