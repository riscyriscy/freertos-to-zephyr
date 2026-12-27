/* One thread that waits for a semaphore, a message queue and a poll signal with k_poll,
 * the job that a queue set does in FreeRTOS. */
#include <zephyr/kernel.h>

struct reading { uint16_t channel; uint16_t value; };

K_SEM_DEFINE(button, 0, 1);
K_MSGQ_DEFINE(readings, sizeof(struct reading), 8, 4);
static struct k_poll_signal tx_done = K_POLL_SIGNAL_INITIALIZER(tx_done);

enum { EV_BUTTON, EV_READINGS, EV_TX_DONE };

static struct k_poll_event events[] = {
    [EV_BUTTON] = K_POLL_EVENT_STATIC_INITIALIZER(
        K_POLL_TYPE_SEM_AVAILABLE, K_POLL_MODE_NOTIFY_ONLY, &button, 0),
    [EV_READINGS] = K_POLL_EVENT_STATIC_INITIALIZER(
        K_POLL_TYPE_MSGQ_DATA_AVAILABLE, K_POLL_MODE_NOTIFY_ONLY, &readings, 0),
    [EV_TX_DONE] = K_POLL_EVENT_STATIC_INITIALIZER(
        K_POLL_TYPE_SIGNAL, K_POLL_MODE_NOTIFY_ONLY, &tx_done, 0),
};

/* The sources, run from a timer expiry in interrupt context. */
static void source(struct k_timer *timer)
{
    static int step;
    struct reading a = { 1, 512 }, b = { 2, 733 };

    switch (step++) {
    case 0: k_sem_give(&button); break;
    case 1: k_msgq_put(&readings, &a, K_NO_WAIT);
            k_msgq_put(&readings, &b, K_NO_WAIT); break;
    case 2: k_poll_signal_raise(&tx_done, 0); break;
    case 3: k_sem_give(&button);
            k_poll_signal_raise(&tx_done, -EIO); break;
    default: k_timer_stop(timer);
    }
}
K_TIMER_DEFINE(source_timer, source, NULL);

static void dispatch(void)
{
    for (;;) {
        int rc = k_poll(events, ARRAY_SIZE(events), K_MSEC(100));

        if (rc == -EAGAIN) {
            printk("t=%3u  nothing for 100 ms, k_poll returned %d\n",
                   k_uptime_get_32(), rc);
            return;
        }
        printk("t=%3u ", k_uptime_get_32());

        /* k_poll reports and takes nothing: the thread takes each object itself */
        if (events[EV_BUTTON].state == K_POLL_STATE_SEM_AVAILABLE &&
            k_sem_take(&button, K_NO_WAIT) == 0) {
            printk(" button");
        }
        if (events[EV_READINGS].state == K_POLL_STATE_MSGQ_DATA_AVAILABLE) {
            struct reading r;

            while (k_msgq_get(&readings, &r, K_NO_WAIT) == 0) {
                printk(" reading(%u)=%u", r.channel, r.value);
            }
        }
        if (events[EV_TX_DONE].state == K_POLL_STATE_SIGNALED) {
            unsigned int signaled;
            int result;

            k_poll_signal_check(&tx_done, &signaled, &result);
            k_poll_signal_reset(&tx_done);
            printk(" tx_done(%d)", result);
        }
        printk("\n");

        /* the kernel sets state and never clears it */
        for (int i = 0; i < ARRAY_SIZE(events); i++) {
            events[i].state = K_POLL_STATE_NOT_READY;
        }
    }
}

static void poll_button(const char *what)
{
    int64_t start = k_uptime_get();
    int rc = k_poll(&events[EV_BUTTON], 1, K_MSEC(100));

    bool set = events[EV_BUTTON].state == K_POLL_STATE_SEM_AVAILABLE;

    printk("%s: rc %d after %d ms, state %s\n", what, rc, (int)(k_uptime_get() - start),
           set ? "SEM_AVAILABLE" : "NOT_READY");
}

static void mistakes(void)
{
    printk("-- the semaphore is given and never taken\n");
    k_sem_give(&button);
    for (int i = 0; i < 3; i++) {
        events[EV_BUTTON].state = K_POLL_STATE_NOT_READY;
        poll_button("poll");
    }

    printk("-- the semaphore is taken and state is left set\n");
    (void)k_sem_take(&button, K_NO_WAIT);
    poll_button("poll");
}

int main(void)
{
    k_timer_start(&source_timer, K_MSEC(20), K_MSEC(20));
    dispatch();
    mistakes();
    return 0;
}
