/* A user-mode thread with a memory partition of its own. CASE selects what the thread does. */
#include <zephyr/kernel.h>
#include <zephyr/app_memory/app_memdomain.h>
#include <zephyr/fatal.h>

void k_sys_fatal_error_handler(unsigned int reason, const struct arch_esf *esf)
{
    ARG_UNUSED(esf);
    printk("fatal error handler: reason %u, thread %s\n", reason, k_thread_name_get(k_current_get()));
    k_fatal_halt(reason);
}

K_APPMEM_PARTITION_DEFINE(app_part);
K_APP_BMEM(app_part) static uint32_t shared_counter;       /* the user thread may touch this */
static uint32_t kernel_only = 0x1234;                        /* ordinary kernel data: it may not */

K_SEM_DEFINE(go, 0, 1);
K_SEM_DEFINE(done, 0, 1);
static struct k_mem_domain dom;

static void user_entry(void *a, void *b, void *c)
{
    ARG_UNUSED(a); ARG_UNUSED(b); ARG_UNUSED(c);
    printk("user thread: running in user mode: %d\n", k_is_user_context());
    shared_counter++;                                       /* inside its partition: allowed */
    printk("user thread: shared_counter = %u\n", shared_counter);
    k_sem_give(&done);                                      /* a system call, checked by the kernel */
#if CASE == 1
    printk("user thread: reads kernel data\n");
    printk("value %u\n", *(volatile uint32_t *)&kernel_only);
#elif CASE == 3
    printk("user thread: writes kernel data\n");
    *(volatile uint32_t *)&kernel_only = 0;
    printk("write done\n");
#elif CASE == 2
    printk("user thread: takes a semaphore it was never granted\n");
    k_sem_take(&go, K_NO_WAIT);
#endif
}

K_THREAD_STACK_DEFINE(ustack, 1024);
static struct k_thread uthread;

int main(void)
{
    struct k_mem_partition *parts[] = { &app_part };
    k_mem_domain_init(&dom, ARRAY_SIZE(parts), parts);

    k_tid_t tid = k_thread_create(&uthread, ustack, K_THREAD_STACK_SIZEOF(ustack), user_entry,
                                  NULL, NULL, NULL, 5, K_USER, K_FOREVER);
    k_thread_name_set(tid, "user");
    k_mem_domain_add_thread(&dom, tid);
    k_thread_access_grant(tid, &done);   /* the object it may use */
    k_thread_start(tid);
    k_sem_take(&done, K_FOREVER);
    k_msleep(50);
    printk("main: kernel_only still %x, shared_counter %u\n", kernel_only, shared_counter);
    return 0;
}
