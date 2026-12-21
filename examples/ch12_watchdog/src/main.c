/* A task watchdog: every thread that must stay alive owns a channel and feeds it. A thread that stops
 * feeding makes its callback run, with the channel and a pointer that the thread gave when it added the
 * channel. The board has no hardware watchdog, so the task watchdog runs from a kernel timer alone. */
#include <zephyr/kernel.h>
#include <zephyr/task_wdt/task_wdt.h>

static void expired(int channel_id, void *user_data)
{
    printk("watchdog: channel %d expired at %u ms, thread %s\n", channel_id, k_uptime_get_32(),
           k_thread_name_get((k_tid_t)user_data));
    task_wdt_delete(channel_id);           /* a product would log the event, stop the outputs and reset here */
}

static void control_entry(void *a, void *b, void *c)
{
    ARG_UNUSED(a); ARG_UNUSED(b); ARG_UNUSED(c);
    int ch = task_wdt_add(200, expired, (void *)k_current_get());
    for (int i = 0; i < 12; i++) {
        task_wdt_feed(ch);
        k_msleep(100);
    }
    printk("control: finished normally\n");
    task_wdt_delete(ch);
}

static void logger_entry(void *a, void *b, void *c)
{
    ARG_UNUSED(a); ARG_UNUSED(b); ARG_UNUSED(c);
    int ch = task_wdt_add(300, expired, (void *)k_current_get());
    uint32_t last = 0;
    for (int i = 0; i < 4; i++) {
        task_wdt_feed(ch);
        last = k_uptime_get_32();
        k_msleep(100);
    }
    printk("logger: last feed at %u ms, then it hangs\n", last);
    k_sleep(K_FOREVER);                   /* a thread that hangs */
}

K_THREAD_DEFINE(control, 1024, control_entry, NULL, NULL, NULL, 5, 0, 50);
K_THREAD_DEFINE(logger, 1024, logger_entry, NULL, NULL, NULL, 6, 0, 50);

int main(void)
{
    int rc = task_wdt_init(NULL);          /* no hardware watchdog behind it */
    printk("task_wdt_init returned %d\n", rc);
    return 0;
}
