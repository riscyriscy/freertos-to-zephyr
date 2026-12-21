/* Memory managers and mutex priority inheritance in Zephyr, against what FreeRTOS projects know */
#include <zephyr/kernel.h>
#include <zephyr/sys/sys_heap.h>

/* ---- k_malloc: the system heap, sized by CONFIG_HEAP_MEM_POOL_SIZE (heap_4 in a FreeRTOS project) ---- */
static void heap_demo(void)
{
    void *p[4];
    int served = 0;
    for (int i = 0; i < 4; i++) {
        p[i] = k_malloc(600);
        served += p[i] != NULL;
    }
    printk("k_malloc(600) four times from a heap of %d bytes: %d served, the last one %s\n",
           CONFIG_HEAP_MEM_POOL_SIZE, served, p[3] == NULL ? "returned NULL" : "succeeded");
    k_free(p[1]);
    void *e = k_malloc(600);
    printk("after k_free of the second block, k_malloc(600) returns %s\n", e != NULL ? "a block" : "NULL");
    k_free(p[0]); k_free(p[2]); k_free(e);
}

/* ---- k_heap: a heap of your own, for one subsystem ---- */
K_HEAP_DEFINE(pkt_heap, 1024);
/* ---- k_mem_slab: fixed blocks, constant time, no fragmentation (a pool of equal buffers) ---- */
K_MEM_SLAB_DEFINE(buf_slab, 64, 4, 4);

static void slab_demo(void)
{
    void *blocks[5];
    int got = 0;
    for (int i = 0; i < 5; i++) {
        if (k_mem_slab_alloc(&buf_slab, &blocks[i], K_NO_WAIT) == 0) { got++; }
    }
    printk("k_mem_slab of 4 blocks of 64 bytes: %d of 5 requests served, %u used, %u free\n", got,
           k_mem_slab_num_used_get(&buf_slab), k_mem_slab_num_free_get(&buf_slab));
    for (int i = 0; i < got; i++) { k_mem_slab_free(&buf_slab, blocks[i]); }

    void *p = k_heap_alloc(&pkt_heap, 200, K_NO_WAIT);
    printk("k_heap_alloc(200) from a private heap: %s\n", p != NULL ? "a block" : "NULL");
    k_heap_free(&pkt_heap, p);
}

/* ---- priority inheritance: low (8) holds the mutex, high (2) waits for it, mid (5) wants the CPU ---- */
K_MUTEX_DEFINE(m);
static void low_fn(void *a, void *b, void *c)
{
    ARG_UNUSED(a); ARG_UNUSED(b); ARG_UNUSED(c);
    k_mutex_lock(&m, K_FOREVER);
    printk("low holds the mutex at priority %d\n", k_thread_priority_get(k_current_get()));
    k_busy_wait(60000);
    printk("low, with high waiting, runs at priority %d\n", k_thread_priority_get(k_current_get()));
    k_mutex_unlock(&m);
    printk("low released the mutex, priority back to %d\n", k_thread_priority_get(k_current_get()));
}
static void high_fn(void *a, void *b, void *c)
{
    ARG_UNUSED(a); ARG_UNUSED(b); ARG_UNUSED(c);
    k_msleep(20);
    printk("high (2) asks for the mutex\n");
    k_mutex_lock(&m, K_FOREVER);
    printk("high got the mutex\n");
    k_mutex_unlock(&m);
}
static void mid_fn(void *a, void *b, void *c)
{
    ARG_UNUSED(a); ARG_UNUSED(b); ARG_UNUSED(c);
    k_msleep(30);
    printk("mid (5) starts a busy loop of 10 ms\n");
    k_busy_wait(10000);
    printk("mid (5) ends\n");
}
K_THREAD_DEFINE(low_tid, 1024, low_fn, NULL, NULL, NULL, 8, 0, 0);
K_THREAD_DEFINE(high_tid, 1024, high_fn, NULL, NULL, NULL, 2, 0, 0);
K_THREAD_DEFINE(mid_tid, 1024, mid_fn, NULL, NULL, NULL, 5, 0, 0);

int main(void)
{
    heap_demo();
    slab_demo();
    return 0;
}
