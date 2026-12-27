/* Byte streams and heap statistics: k_pipe and ring_buf in the place of FreeRTOS stream buffers, and the
 * runtime statistics of a k_heap in the place of xPortGetFreeHeapSize() and its relatives. */
#include <zephyr/kernel.h>
#include <zephyr/sys/ring_buffer.h>
#include <zephyr/sys/sys_heap.h>
#include <zephyr/sys/mem_stats.h>
#include <string.h>

K_PIPE_DEFINE(stream, 16, 1);        /* 16 bytes of buffer, alignment 1 */
RING_BUF_DECLARE(isr_ring, 32);      /* lock-free, one writer and one reader */
K_HEAP_DEFINE(pool, 1024);

static void pipe_demo(void)
{
    uint8_t out[20], in[20];
    for (int i = 0; i < 20; i++) { out[i] = i; }

    int w = k_pipe_write(&stream, out, 20, K_NO_WAIT);
    printk("pipe: write of 20 bytes into a 16 byte pipe with K_NO_WAIT returned %d\n", w);
    w = k_pipe_write(&stream, out, 4, K_NO_WAIT);
    printk("pipe: write when full returned %d (EAGAIN is %d)\n", w, EAGAIN);

    int r = k_pipe_read(&stream, in, 4, K_NO_WAIT);
    printk("pipe: read asking for 4 returned %d, first byte %d\n", r, in[0]);
    r = k_pipe_read(&stream, in, 20, K_NO_WAIT);
    printk("pipe: read asking for 20 returned %d (the rest of the stream)\n", r);
    r = k_pipe_read(&stream, in, 20, K_MSEC(50));
    printk("pipe: read of an empty pipe with a 50 ms timeout returned %d\n", r);
}

/* A message buffer keeps message boundaries. Zephyr has no such object; the usual forms are a k_msgq of
 * fixed size items, or a length byte in front of each message in a ring buffer. The item calls of
 * ring_buf (ring_buf_item_put and ring_buf_item_get) are not in the default header of release 4.5. */
static void put_message(const char *text)
{
    uint8_t len = strlen(text);

    if (ring_buf_space_get(&isr_ring) < sizeof(len) + len) {
        return;                     /* no room for the whole message: drop it */
    }
    ring_buf_put(&isr_ring, &len, 1);
    ring_buf_put(&isr_ring, (const uint8_t *)text, len);
}

static void message_demo(void)
{
    put_message("hello");
    put_message("zephyr kernel");
    printk("ring_buf holds %u bytes for two messages of 5 and 13 bytes\n", ring_buf_size_get(&isr_ring));

    for (int i = 0; i < 2; i++) {
        uint8_t len, text[16] = {0};
        ring_buf_get(&isr_ring, &len, 1);
        ring_buf_get(&isr_ring, text, len);
        printk("message %d: %u bytes, \"%s\"\n", i + 1, len, text);
    }
}

static void heap_stats(const char *when)
{
    struct sys_memory_stats st;
    sys_heap_runtime_stats_get(&pool.heap, &st);
    printk("heap %-28s free %4zu, allocated %4zu, peak allocated %4zu\n", when, st.free_bytes,
           st.allocated_bytes, st.max_allocated_bytes);
}

static void heap_demo(void)
{
    struct sys_memory_stats st;

    heap_stats("at start");
    void *blk[4];
    for (int i = 0; i < 4; i++) {
        blk[i] = k_heap_alloc(&pool, 200, K_NO_WAIT);
    }
    heap_stats("after four blocks of 200");
    k_heap_free(&pool, blk[0]);
    k_heap_free(&pool, blk[2]);
    sys_heap_runtime_stats_get(&pool.heap, &st);
    void *big = k_heap_alloc(&pool, 300, K_NO_WAIT);
    printk("heap: a block of 300 %s with %zu bytes free in total, in two holes of 204 bytes and a tail of 124\n",
           big ? "was served" : "was refused", st.free_bytes);
    void *fit = k_heap_alloc(&pool, 200, K_NO_WAIT);
    printk("heap: a block of 200 %s\n", fit ? "was served from a hole" : "was refused");
    heap_stats("with one hole reused");
    k_heap_free(&pool, blk[1]); k_heap_free(&pool, blk[3]); k_heap_free(&pool, fit);
    heap_stats("after freeing everything");
}

int main(void)
{
    pipe_demo();
    message_demo();
    heap_demo();
    return 0;
}
