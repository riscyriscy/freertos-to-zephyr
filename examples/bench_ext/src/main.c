/* Costs that Chapter 18 left out: a system call from a user thread against the same call from a kernel
 * thread, one log call in deferred and in immediate mode, printk, and one shell command. The unit is the
 * count of 40 ns steps of the emulated mps2/an386, measured with CMSDK Timer0 as in the bench example. */
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/printk.h>
#if defined(CONFIG_SHELL)
#include <zephyr/shell/shell.h>
#include <zephyr/shell/shell_dummy.h>
#endif

LOG_MODULE_REGISTER(bench_ext, LOG_LEVEL_INF);

#define N 1000
#define NLOG 20
#define TIMER0_CTRL (*(volatile uint32_t *)0x40000000u)
#define TIMER0_VAL  (*(volatile uint32_t *)0x40000004u)
#define TIMER0_RLD  (*(volatile uint32_t *)0x40000008u)
static inline uint32_t cycles(void) { return 0xFFFFFFFFu - TIMER0_VAL; }

K_SEM_DEFINE(bin, 0, 1);
K_SEM_DEFINE(done, 0, 1);
K_THREAD_STACK_DEFINE(stack, 2048);
static struct k_thread worker;

static void loop_empty(void *a, void *b, void *c)
{
    ARG_UNUSED(a); ARG_UNUSED(b); ARG_UNUSED(c);
    for (int i = 0; i < N; i++) { __asm__ volatile("" ::: "memory"); }
    k_sem_give(&done);
}

static void loop_sem(void *a, void *b, void *c)
{
    ARG_UNUSED(a); ARG_UNUSED(b); ARG_UNUSED(c);
    for (int i = 0; i < N; i++) { k_sem_give(&bin); k_sem_take(&bin, K_NO_WAIT); }
    k_sem_give(&done);
}

/* run fn in a new thread, user mode or not, and return the cycles that main saw */
static uint32_t run(k_thread_entry_t fn, uint32_t options)
{
    k_tid_t t = k_thread_create(&worker, stack, K_THREAD_STACK_SIZEOF(stack), fn, NULL, NULL, NULL, 2,
                                options, K_FOREVER);
    k_thread_access_grant(t, &bin, &done);
    uint32_t t0 = cycles();
    k_thread_start(t);
    k_sem_take(&done, K_FOREVER);
    uint32_t t1 = cycles();
    k_thread_join(t, K_FOREVER);
    return t1 - t0;
}

static void show(const char *what, uint32_t total, uint32_t base, uint32_t n)
{
    uint32_t x10 = (total - base) * 10u / n;
    printk("%-44s %5u.%u\n", what, x10 / 10u, x10 % 10u);
}

int main(void)
{
    TIMER0_RLD = 0xFFFFFFFFu;
    TIMER0_CTRL = 1u;
    k_msleep(50);

    uint32_t base_k = run(loop_empty, 0);
    uint32_t base_u = run(loop_empty, K_USER);
    uint32_t k = run(loop_sem, 0);
    uint32_t u = run(loop_sem, K_USER);
    printk("steps per call, average of %d repetitions, empty loop removed\n", N);
    show("semaphore give + take, kernel thread", k, base_k, N);
    show("semaphore give + take, user thread", u, base_u, N);

    uint32_t t0 = cycles();
    for (int i = 0; i < NLOG; i++) { LOG_INF("sample %d value %d", i, i * 3); }
    uint32_t t1 = cycles();
    show("LOG_INF with two integers", t1 - t0, 0, NLOG);

    t0 = cycles();
    for (int i = 0; i < NLOG; i++) { printk("sample %d value %d\n", i, i * 3); }
    t1 = cycles();
    show("printk with two integers", t1 - t0, 0, NLOG);

#if defined(CONFIG_SHELL)
    const struct shell *sh = shell_backend_dummy_get_ptr();
    k_msleep(200);
    t0 = cycles();
    int rc = shell_execute_cmd(sh, "kernel uptime");
    t1 = cycles();
    printk("shell command \"kernel uptime\" returned %d\n", rc);
    show("shell_execute_cmd, kernel uptime", t1 - t0, 0, 1);
#endif
    return 0;
}
