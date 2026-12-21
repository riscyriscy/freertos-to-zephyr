/* Mistakes that FreeRTOS habits lead to. Build with -DCASE=n; each case fails in its own way. */
#include <zephyr/kernel.h>

K_SEM_DEFINE(s, 0, 1);

#if CASE == 1
K_EVENT_DEFINE(ev);                       /* needs CONFIG_EVENTS=y, which prj.conf does not set */
#endif
#if CASE == 3
K_THREAD_STACK_DEFINE(stk, 512);
static struct k_thread thr;
#endif

int main(void)
{
#if CASE == 1
    k_event_post(&ev, 1);
#elif CASE == 2
    k_sem_take(&s, 500);                  /* a bare integer, as vTaskDelay(500) would be written */
#elif CASE == 3
    size_t unused;
    k_tid_t t = k_thread_create(&thr, stk, K_THREAD_STACK_SIZEOF(stk), (k_thread_entry_t)k_yield,
                                NULL, NULL, NULL, 5, 0, K_NO_WAIT);
    k_thread_stack_space_get(t, &unused);  /* needs CONFIG_INIT_STACKS and CONFIG_THREAD_STACK_INFO */
#endif
    return 0;
}
