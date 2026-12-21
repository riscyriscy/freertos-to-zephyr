/* Code written for CMSIS-RTOS v2 runs on Zephyr through its compatibility layer: no Zephyr calls here. */
#include <stdio.h>
#include <cmsis_os2.h>

static osMessageQueueId_t q;
static osMutexId_t lock;
static uint32_t stored;

static void timer_cb(void *arg)
{
    static uint32_t seq;
    (void)arg;
    uint32_t v = seq++;
    osMessageQueuePut(q, &v, 0, 0);
}

static void consumer(void *arg)
{
    (void)arg;
    uint32_t v;
    for (;;) {
        if (osMessageQueueGet(q, &v, NULL, osWaitForever) == osOK) {
            osMutexAcquire(lock, osWaitForever);
            stored++;
            osMutexRelease(lock);
        }
    }
}

int main(void)
{
    q = osMessageQueueNew(8, sizeof(uint32_t), NULL);
    lock = osMutexNew(NULL);
    osThreadAttr_t attr = { .name = "consumer", .priority = osPriorityAboveNormal };
    osThreadNew(consumer, NULL, &attr);
    osTimerId_t t = osTimerNew(timer_cb, osTimerPeriodic, NULL, NULL);
    osTimerStart(t, 100);
    for (int i = 1; i <= 3; i++) {
        osDelay(1000);
        osMutexAcquire(lock, osWaitForever);
        printf("t=%ds stored=%u samples\n", i, (unsigned)stored);
        osMutexRelease(lock);
    }
    return 0;
}
