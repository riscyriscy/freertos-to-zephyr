/* The sampler of chapters 9 and 10, written against osal.h only: it builds for FreeRTOS and for Zephyr. */
#include "osal.h"
#include "ringbuf.h"

struct sample {
    uint32_t seq;
    int32_t value;
};

static osal_queue_t *sample_q;
static osal_mutex_t *history_lock;
static uint8_t history_storage[64];
static ringbuf_t history;
static uint32_t seq;

static void produce(void)
{
    struct sample s = { .seq = seq++, .value = (int32_t)(osal_now_ms() % 1000u) };

    if (!osal_queue_put(sample_q, &s, 0)) {
        osal_log("queue full, dropped sample %u", (unsigned)s.seq);
    }
}

static void consumer(void *arg)
{
    (void)arg;
    struct sample s;

    for (;;) {
        osal_queue_get(sample_q, &s, OSAL_FOREVER);
        osal_mutex_lock(history_lock);
        (void)ringbuf_put(&history, (uint8_t)(s.value & 0xff));
        osal_mutex_unlock(history_lock);
    }
}

void app_run(void)
{
    ringbuf_init(&history, history_storage, sizeof(history_storage));
    sample_q = osal_queue_create(sizeof(struct sample), 8);
    history_lock = osal_mutex_create();
    osal_thread_create("consumer", consumer, NULL, 2);
    osal_log("sampler, period 100 ms");
    osal_periodic(100, produce);

    for (int tick = 0; tick < 10; tick++) {
        osal_sleep_ms(1000);
        osal_mutex_lock(history_lock);
        uint32_t n = ringbuf_count(&history);
        osal_mutex_unlock(history_lock);
        osal_log("t=%ds history=%u samples", tick + 1, (unsigned)n);
    }
    osal_exit();
}
