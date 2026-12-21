/* A thread overflows its stack on purpose. The kernel reports the fatal error with the thread name. */
#include <zephyr/kernel.h>
#include <zephyr/fatal.h>

void k_sys_fatal_error_handler(unsigned int reason, const struct arch_esf *esf)
{
    ARG_UNUSED(esf);
    printk("fatal error handler: reason %u, thread %s\n", reason, k_thread_name_get(k_current_get()));
    k_fatal_halt(reason);               /* a product would log the record and reset here */
}

static volatile int sink;

static int recurse(int depth)
{
    volatile char buf[64];
    buf[0] = (char)depth;
    sink += buf[0];
    return recurse(depth + 1) + buf[0];  /* not a tail call: the stack grows on every level */
}

static void bad_entry(void *a, void *b, void *c)
{
    ARG_UNUSED(a); ARG_UNUSED(b); ARG_UNUSED(c);
    printk("bad thread: stack of 512 bytes, recursing\n");
    recurse(0);
}
K_THREAD_DEFINE(bad_tid, 512, bad_entry, NULL, NULL, NULL, 5, 0, 0);

int main(void)
{
    printk("main running; HW_STACK_PROTECTION=%d STACK_SENTINEL=%d\n",
           IS_ENABLED(CONFIG_HW_STACK_PROTECTION), IS_ENABLED(CONFIG_STACK_SENTINEL));
    return 0;
}
