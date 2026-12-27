/* The operating system calls that the application uses, and nothing else. Two backends implement them:
 * freertos/osal_freertos.c and zephyr/osal_zephyr.c. */
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define OSAL_FOREVER 0xFFFFFFFFu

typedef struct osal_queue osal_queue_t;
typedef struct osal_mutex osal_mutex_t;

osal_queue_t *osal_queue_create(size_t item_size, size_t depth);
bool osal_queue_put(osal_queue_t *q, const void *item, uint32_t timeout_ms);
bool osal_queue_get(osal_queue_t *q, void *item, uint32_t timeout_ms);

osal_mutex_t *osal_mutex_create(void);
void osal_mutex_lock(osal_mutex_t *m);
void osal_mutex_unlock(osal_mutex_t *m);

/* level 1 is the lowest priority that the application uses, higher levels are more urgent */
void osal_thread_create(const char *name, void (*entry)(void *), void *arg, int level);
void osal_sleep_ms(uint32_t ms);
uint32_t osal_now_ms(void);

/* The callback runs in a thread, never in an interrupt. It must not block, because the FreeRTOS
 * timer task runs it: a call to osal_queue_put from the callback passes a timeout of 0 */
void osal_periodic(uint32_t period_ms, void (*callback)(void));

void osal_log(const char *fmt, ...);
void osal_exit(void);

/* The application, written once */
void app_run(void);
