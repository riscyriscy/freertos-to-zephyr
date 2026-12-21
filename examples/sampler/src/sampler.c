#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include "sampler.h"

LOG_MODULE_DECLARE(app, CONFIG_APP_LOG_LEVEL);

/* Static allocation, like xQueueCreateStatic: copies items, ISR-safe with K_NO_WAIT */
K_MSGQ_DEFINE(sample_q, sizeof(struct sample), CONFIG_APP_QUEUE_DEPTH, 4);

static uint32_t seq;

/* Runs in the system workqueue thread: may block, log, take mutexes */
static void sample_work_handler(struct k_work *work)
{
    ARG_UNUSED(work);
    struct sample s = {
        .seq = seq++,
        .value = (int32_t)(k_uptime_get_32() % 1000U),
    };

    if (k_msgq_put(&sample_q, &s, K_NO_WAIT) != 0) {
        LOG_WRN("queue full, dropped sample %u", s.seq);
    }
}
static K_WORK_DEFINE(sample_work, sample_work_handler);

/* k_timer expiry runs in ISR context (unlike a FreeRTOS timer-service callback).
 * Keep it short and defer the real work to a thread. */
static void sample_timer_expiry(struct k_timer *timer)
{
    ARG_UNUSED(timer);
    k_work_submit(&sample_work);
}
static K_TIMER_DEFINE(sample_timer, sample_timer_expiry, NULL);

void sampler_start(void)
{
    k_timer_start(&sample_timer, K_MSEC(CONFIG_APP_SAMPLE_PERIOD_MS),
                  K_MSEC(CONFIG_APP_SAMPLE_PERIOD_MS));
}

int sampler_get(struct sample *out, k_timeout_t timeout)
{
    return k_msgq_get(&sample_q, out, timeout);
}
