#include <zephyr/ztest.h>
#include <ringbuf.h>

static uint8_t storage[4];
static ringbuf_t rb;

static void before_each(void *fixture)
{
    ARG_UNUSED(fixture);
    ringbuf_init(&rb, storage, sizeof(storage));
}

ZTEST_SUITE(ringbuf, NULL, NULL, before_each, NULL, NULL);

ZTEST(ringbuf, test_fifo_order)
{
    uint8_t b;

    zassert_true(ringbuf_put(&rb, 1));
    zassert_true(ringbuf_put(&rb, 2));
    zassert_true(ringbuf_get(&rb, &b));
#ifdef BROKEN_EXPECTATION
    zassert_equal(b, 2, "expected FIFO order");
#else
    zassert_equal(b, 1, "expected FIFO order");
#endif
}

ZTEST(ringbuf, test_full_and_empty)
{
    uint8_t b;

    for (int i = 0; i < 4; i++) {
        zassert_true(ringbuf_put(&rb, (uint8_t)i));
    }
    zassert_false(ringbuf_put(&rb, 99), "put must fail when full");
    zassert_equal(ringbuf_count(&rb), 4);

    for (int i = 0; i < 4; i++) {
        zassert_true(ringbuf_get(&rb, &b));
    }
    zassert_false(ringbuf_get(&rb, &b), "get must fail when empty");
}
