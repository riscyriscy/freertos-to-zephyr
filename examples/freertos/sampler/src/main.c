/* The sampler of the Zephyr examples, written for FreeRTOS: a periodic software timer produces samples,
 * a consumer task stores them in the ring buffer, and the main task reports once a second. */
#include <stdio.h>
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
#include "timers.h"
#include "platform.h"
#include "ringbuf.h"

#define SAMPLE_PERIOD_MS 100
#define QUEUE_DEPTH      8

struct sample { uint32_t seq; int32_t value; };

static QueueHandle_t sample_q;
static SemaphoreHandle_t history_lock;
static uint8_t history_storage[64];
static ringbuf_t history;
static uint32_t seq;

#define LOG(...) do { uint32_t ms_ = xTaskGetTickCount(); \
    printf("[%02lu:%02lu:%02lu.%03lu] ", ms_ / 3600000, ms_ / 60000 % 60, ms_ / 1000 % 60, ms_ % 1000); \
    printf(__VA_ARGS__); printf("\n"); } while (0)

/* Runs in the timer service task: may block, but a long callback delays every other timer */
static void sample_timer_cb(TimerHandle_t t)
{
    (void)t;
    struct sample s = { .seq = seq++, .value = (int32_t)(xTaskGetTickCount() % 1000U) };
    if (xQueueSend(sample_q, &s, 0) != pdPASS) {
        LOG("queue full, dropped sample %lu", s.seq);
    }
}

static void consumer(void *arg)
{
    (void)arg;
    struct sample s;
    for (;;) {
        xQueueReceive(sample_q, &s, portMAX_DELAY);
        xSemaphoreTake(history_lock, portMAX_DELAY);
        (void)ringbuf_put(&history, (uint8_t)(s.value & 0xff));
        xSemaphoreGive(history_lock);
    }
}

static void reporter(void *arg)
{
    (void)arg;
    ringbuf_init(&history, history_storage, sizeof history_storage);
    LOG("sampler on mps2-an386, period %d ms", SAMPLE_PERIOD_MS);
    TimerHandle_t timer = xTimerCreate("sample", pdMS_TO_TICKS(SAMPLE_PERIOD_MS), pdTRUE, NULL, sample_timer_cb);
    xTimerStart(timer, 0);
    for (int tick = 0; tick < 10; tick++) {
        vTaskDelay(pdMS_TO_TICKS(1000));
        xSemaphoreTake(history_lock, portMAX_DELAY);
        uint32_t n = ringbuf_count(&history);
        xSemaphoreGive(history_lock);
        LOG("t=%ds history=%lu samples", tick + 1, n);
    }
    platform_exit(0);
}

int main(void)
{
    platform_init();
    setvbuf(stdout, NULL, _IONBF, 0);
    sample_q = xQueueCreate(QUEUE_DEPTH, sizeof(struct sample));
    history_lock = xSemaphoreCreateMutex();
    xTaskCreate(consumer, "consumer", 256, NULL, 2, NULL);
    xTaskCreate(reporter, "reporter", 256, NULL, 1, NULL);
    vTaskStartScheduler();
    return 0;
}
