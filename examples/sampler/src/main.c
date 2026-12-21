#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/app_version.h>          /* generated from ./VERSION */
#include <ringbuf.h>                    /* from our module */
#include "sampler.h"

LOG_MODULE_REGISTER(app, CONFIG_APP_LOG_LEVEL);

#define LED_NODE DT_ALIAS(led0)
#if DT_NODE_HAS_STATUS_OKAY(LED_NODE)
static const struct gpio_dt_spec led = GPIO_DT_SPEC_GET(LED_NODE, gpios);
#define HAVE_LED 1
#endif

#if DT_NODE_HAS_PROP(DT_PATH(zephyr_user), strobe_gpios)
static const struct gpio_dt_spec strobe =
    GPIO_DT_SPEC_GET(DT_PATH(zephyr_user), strobe_gpios);
#define HAVE_STROBE 1
#endif

static uint8_t history_storage[64];
static ringbuf_t history;
K_MUTEX_DEFINE(history_lock);

/* Consumer thread. Priority 5 is preemptible; LOWER number = HIGHER priority. */
static void consumer(void *p1, void *p2, void *p3)
{
    ARG_UNUSED(p1); ARG_UNUSED(p2); ARG_UNUSED(p3);
    struct sample s;

    while (true) {
        sampler_get(&s, K_FOREVER);

        k_mutex_lock(&history_lock, K_FOREVER);
        (void)ringbuf_put(&history, (uint8_t)(s.value & 0xff));
        k_mutex_unlock(&history_lock);

#ifdef HAVE_STROBE
        gpio_pin_toggle_dt(&strobe);
#endif
        LOG_DBG("sample %u = %d", s.seq, s.value);
    }
}
K_THREAD_DEFINE(consumer_tid, 1024, consumer, NULL, NULL, NULL, 5, 0, 0);

/* main() is already a thread; the scheduler is running before it is called. */
int main(void)
{
    LOG_INF("sampler %s on %s, period %d ms", APP_VERSION_STRING, CONFIG_BOARD,
            CONFIG_APP_SAMPLE_PERIOD_MS);

    ringbuf_init(&history, history_storage, sizeof(history_storage));

#ifdef HAVE_LED
    if (!gpio_is_ready_dt(&led)) {
        LOG_ERR("LED GPIO not ready");
        return -ENODEV;
    }
    gpio_pin_configure_dt(&led, GPIO_OUTPUT_INACTIVE);
#endif
#ifdef HAVE_STROBE
    gpio_pin_configure_dt(&strobe, GPIO_OUTPUT_INACTIVE);
#endif

    sampler_start();

    for (int tick = 0; ; tick++) {
        k_msleep(1000);
#ifdef HAVE_LED
        gpio_pin_toggle_dt(&led);
#endif
        k_mutex_lock(&history_lock, K_FOREVER);
        uint32_t n = ringbuf_count(&history);
        k_mutex_unlock(&history_lock);

        LOG_INF("t=%ds history=%u samples", tick + 1, n);
    }
    return 0;
}
