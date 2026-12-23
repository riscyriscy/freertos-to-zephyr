#include <stdarg.h>
#include <stdio.h>
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
#include "timers.h"
#include "osal.h"
#include "platform.h"

struct osal_queue { QueueHandle_t h; };
struct osal_mutex { SemaphoreHandle_t h; };

static TickType_t ticks(uint32_t ms) { return ms == OSAL_FOREVER ? portMAX_DELAY : pdMS_TO_TICKS(ms); }

osal_queue_t *osal_queue_create(size_t item_size, size_t depth)
{
    osal_queue_t *q = pvPortMalloc(sizeof *q);
    q->h = xQueueCreate(depth, item_size);
    return q;
}
bool osal_queue_put(osal_queue_t *q, const void *item, uint32_t ms) { return xQueueSend(q->h, item, ticks(ms)) == pdPASS; }
bool osal_queue_get(osal_queue_t *q, void *item, uint32_t ms) { return xQueueReceive(q->h, item, ticks(ms)) == pdPASS; }

osal_mutex_t *osal_mutex_create(void)
{
    osal_mutex_t *m = pvPortMalloc(sizeof *m);
    m->h = xSemaphoreCreateMutex();
    return m;
}
void osal_mutex_lock(osal_mutex_t *m) { xSemaphoreTake(m->h, portMAX_DELAY); }
void osal_mutex_unlock(osal_mutex_t *m) { xSemaphoreGive(m->h); }

struct thread_start { void (*entry)(void *); void *arg; };
static void thread_trampoline(void *p)
{
    struct thread_start ts = *(struct thread_start *)p;
    vPortFree(p);
    ts.entry(ts.arg);
    vTaskDelete(NULL);
}
void osal_thread_create(const char *name, void (*entry)(void *), void *arg, int level)
{
    struct thread_start *ts = pvPortMalloc(sizeof *ts);
    ts->entry = entry;
    ts->arg = arg;
    xTaskCreate(thread_trampoline, name, 256, ts, (UBaseType_t)level, NULL);
}
void osal_sleep_ms(uint32_t ms) { vTaskDelay(pdMS_TO_TICKS(ms)); }
uint32_t osal_now_ms(void) { return (uint32_t)((uint64_t)xTaskGetTickCount() * 1000u / configTICK_RATE_HZ); }

static void (*periodic_cb)(void);
static void timer_cb(TimerHandle_t t) { (void)t; periodic_cb(); }       /* the timer service task: a thread */
void osal_periodic(uint32_t period_ms, void (*callback)(void))
{
    periodic_cb = callback;
    xTimerStart(xTimerCreate("periodic", pdMS_TO_TICKS(period_ms), pdTRUE, NULL, timer_cb), 0);
}

void osal_log(const char *fmt, ...)
{
    uint32_t ms = osal_now_ms();
    va_list ap;
    printf("[%02lu:%02lu:%02lu.%03lu] ", ms / 3600000, ms / 60000 % 60, ms / 1000 % 60, ms % 1000);
    va_start(ap, fmt);
    vprintf(fmt, ap);
    va_end(ap);
    printf("\n");
}
void osal_exit(void) { platform_exit(0); }

static void app_task(void *arg) { (void)arg; app_run(); }
int main(void)
{
    platform_init();
    setvbuf(stdout, NULL, _IONBF, 0);
    xTaskCreate(app_task, "app", 512, NULL, 1, NULL);
    vTaskStartScheduler();
    return 0;
}
