/* Two cores: which cpu a thread runs on, how a lock keeps a shared counter right, and how a thread is
 * pinned. The board is the qemu_cortex_a53 model with two cores. */
#include <zephyr/kernel.h>
#include <zephyr/arch/cpu.h>
#include <zephyr/sys/atomic.h>

#define ROUNDS 200000
#define WORK   30000000            /* iterations of a busy loop, roughly 100 ms to 200 ms */

static struct k_spinlock lock;
static volatile uint32_t unguarded;           /* read-modify-write with no protection */
static uint32_t guarded;
static atomic_t atomic_count;
static K_SEM_DEFINE(done, 0, 2);

static void where_entry(void *name, void *b, void *c)
{
    ARG_UNUSED(b); ARG_UNUSED(c);
    uint32_t t0 = k_uptime_get_32();
    uint32_t first = (arch_proc_id() & 0xff);
    volatile uint32_t x = 0;
    for (uint32_t i = 0; i < WORK; i++) {     /* work that needs the processor, unlike k_busy_wait */
        x += i;
    }
    printk("%s started on cpu %u, ended on cpu %u after %u ms\n", (char *)name, first, (arch_proc_id() & 0xff),
           k_uptime_get_32() - t0);
    k_sem_give(&done);
}

static void count_entry(void *a, void *b, void *c)
{
    ARG_UNUSED(a); ARG_UNUSED(b); ARG_UNUSED(c);
    for (int i = 0; i < ROUNDS; i++) {
        unguarded++;
        k_spinlock_key_t k = k_spin_lock(&lock);
        guarded++;
        k_spin_unlock(&lock, k);
        atomic_inc(&atomic_count);
    }
    k_sem_give(&done);
}

K_THREAD_STACK_DEFINE(s1, 2048);
K_THREAD_STACK_DEFINE(s2, 2048);
static struct k_thread t1, t2;

int main(void)
{
    printk("cpus: %d, main starts on cpu %u\n", arch_num_cpus(), (arch_proc_id() & 0xff));

    /* 1. two threads of equal priority, one busy loop each */
    uint32_t t0 = k_uptime_get_32();
    k_tid_t a = k_thread_create(&t1, s1, 2048, where_entry, "thread A", NULL, NULL, 5, 0, K_NO_WAIT);
    k_tid_t b = k_thread_create(&t2, s2, 2048, where_entry, "thread B", NULL, NULL, 5, 0, K_NO_WAIT);
    k_thread_name_set(a, "A"); k_thread_name_set(b, "B");
    k_sem_take(&done, K_FOREVER); k_sem_take(&done, K_FOREVER);
    printk("both finished after %u ms, so they ran side by side\n", k_uptime_get_32() - t0);
    k_thread_join(a, K_FOREVER); k_thread_join(b, K_FOREVER);

    /* 2. the same two threads on one cpu take twice as long */
    k_thread_create(&t1, s1, 2048, where_entry, "thread A", NULL, NULL, 5, 0, K_FOREVER);
    k_thread_create(&t2, s2, 2048, where_entry, "thread B", NULL, NULL, 5, 0, K_FOREVER);
    k_thread_cpu_pin(&t1, 0);
    k_thread_cpu_pin(&t2, 0);
    t0 = k_uptime_get_32();
    k_thread_start(&t1); k_thread_start(&t2);
    k_sem_take(&done, K_FOREVER); k_sem_take(&done, K_FOREVER);
    printk("pinned to cpu 0, both finished after %u ms\n", k_uptime_get_32() - t0);
    k_thread_join(&t1, K_FOREVER); k_thread_join(&t2, K_FOREVER);

    /* 3. two threads on two cpus increment shared counters */
    k_thread_create(&t1, s1, 2048, count_entry, NULL, NULL, NULL, 5, 0, K_NO_WAIT);
    k_thread_create(&t2, s2, 2048, count_entry, NULL, NULL, NULL, 5, 0, K_NO_WAIT);
    k_sem_take(&done, K_FOREVER); k_sem_take(&done, K_FOREVER);
    printk("two threads, %d increments each: unguarded %u, k_spin_lock %u, atomic %ld, expected %d\n",
           ROUNDS, unguarded, guarded, (long)atomic_get(&atomic_count), 2 * ROUNDS);
    return 0;
}
