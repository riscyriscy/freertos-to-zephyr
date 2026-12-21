/* The sampler with zbus and the state machine framework: the producer publishes on a channel, a listener
 * runs in the publisher's context, a subscriber thread stores the samples, and a state machine tracks
 * whether the history is filling or full. */
#include <zephyr/kernel.h>
#include <zephyr/zbus/zbus.h>
#include <zephyr/smf.h>
#include <ringbuf.h>

struct sample {
    uint32_t seq;
    int32_t value;
};

/* ---- the channel and its observers: declared once, with no queue object to pass around ---- */
static void on_sample(const struct zbus_channel *chan);
ZBUS_LISTENER_DEFINE(print_listener, on_sample);
ZBUS_SUBSCRIBER_DEFINE(store_sub, 8);
ZBUS_CHAN_DEFINE(sample_chan, struct sample, NULL, NULL,
                 ZBUS_OBSERVERS(print_listener, store_sub), ZBUS_MSG_INIT(.seq = 0, .value = 0));

/* ---- state machine: FILLING until the history is full, then FULL ---- */
enum state { FILLING, FULL };
static const struct smf_state states[];
static struct smf_ctx ctx;
static struct { bool full; } sm_data;

static void filling_entry(void *o) { ARG_UNUSED(o); printk("  state FILLING entered\n"); }
static enum smf_state_result filling_run(void *o)
{
    ARG_UNUSED(o);
    if (sm_data.full) {
        smf_set_state(&ctx, &states[FULL]);
    }
    return SMF_EVENT_HANDLED;
}
static void full_entry(void *o) { ARG_UNUSED(o); printk("  state FULL entered\n"); }
static enum smf_state_result full_run(void *o) { ARG_UNUSED(o); return SMF_EVENT_HANDLED; }
static const struct smf_state states[] = {
    [FILLING] = SMF_CREATE_STATE(filling_entry, filling_run, NULL, NULL, NULL),
    [FULL]    = SMF_CREATE_STATE(full_entry, full_run, NULL, NULL, NULL),
};

static uint8_t storage[16];
static ringbuf_t history;

/* A listener runs in the context of whoever publishes: keep it short */
static void on_sample(const struct zbus_channel *chan)
{
    const struct sample *s = zbus_chan_const_msg(chan);

    if (s->seq % 5 == 0) {
        printk("listener: sample %u = %d\n", s->seq, s->value);
    }
}

static void store_thread(void *a, void *b, void *c)
{
    ARG_UNUSED(a); ARG_UNUSED(b); ARG_UNUSED(c);
    const struct zbus_channel *chan;
    struct sample s;

    while (zbus_sub_wait(&store_sub, &chan, K_FOREVER) == 0) {
        zbus_chan_read(chan, &s, K_NO_WAIT);
        if (!ringbuf_put(&history, (uint8_t)s.value)) {
            sm_data.full = true;
        }
        smf_run_state(&ctx);
    }
}
K_THREAD_DEFINE(store_tid, 1024, store_thread, NULL, NULL, NULL, 5, 0, 0);

static uint32_t seq;
static void publish_work(struct k_work *w)
{
    ARG_UNUSED(w);
    uint32_t n = seq++;
    struct sample s = { .seq = n, .value = (int32_t)((n * 37U) % 1000U) };

    zbus_chan_pub(&sample_chan, &s, K_NO_WAIT);
}
static K_WORK_DEFINE(work, publish_work);
static void expiry(struct k_timer *t) { ARG_UNUSED(t); k_work_submit(&work); }
static K_TIMER_DEFINE(timer, expiry, NULL);

int main(void)
{
    ringbuf_init(&history, storage, sizeof(storage));
    smf_set_initial(&ctx, &states[FILLING]);
    k_timer_start(&timer, K_MSEC(100), K_MSEC(100));
    k_msleep(2500);
    k_timer_stop(&timer);
    printk("history holds %u samples, sample counter %u\n", ringbuf_count(&history), seq);
    return 0;
}
