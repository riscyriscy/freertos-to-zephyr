/* A work item that runs when a semaphore is given or when a timeout passes, with no thread
 * of its own: k_work_poll. */
#include <zephyr/kernel.h>

K_SEM_DEFINE(rx_ready, 0, 1);

static struct k_poll_event rx_event = K_POLL_EVENT_STATIC_INITIALIZER(
    K_POLL_TYPE_SEM_AVAILABLE, K_POLL_MODE_NOTIFY_ONLY, &rx_ready, 0);
static struct k_work_poll rx_work;

static void rx_handler(struct k_work *work)
{
    struct k_work_poll *pw = CONTAINER_OF(work, struct k_work_poll, work);

    if (pw->poll_result == 0) {
        (void)k_sem_take(&rx_ready, K_NO_WAIT);
        printk("t=%3u  data, handler in %s\n", k_uptime_get_32(),
               k_thread_name_get(k_current_get()));
    } else {
        printk("t=%3u  no data for 100 ms, poll_result %d\n", k_uptime_get_32(),
               pw->poll_result);
    }

    /* a triggered work item fires once: reset the event and submit again */
    rx_event.state = K_POLL_STATE_NOT_READY;
    (void)k_work_poll_submit(pw, &rx_event, 1, K_MSEC(100));
}

int main(void)
{
    k_work_poll_init(&rx_work, rx_handler);
    (void)k_work_poll_submit(&rx_work, &rx_event, 1, K_MSEC(100));

    k_msleep(30);
    k_sem_give(&rx_ready);
    k_msleep(30);
    k_sem_give(&rx_ready);
    k_msleep(150);

    printk("t=%3u  k_work_poll_cancel returned %d\n", k_uptime_get_32(),
           k_work_poll_cancel(&rx_work));
    k_sem_give(&rx_ready);
    k_msleep(30);
    printk("t=%3u  semaphore count %u after a give with the work cancelled\n",
           k_uptime_get_32(), k_sem_count_get(&rx_ready));
    return 0;
}
