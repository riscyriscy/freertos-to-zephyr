#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/init.h>

/* ---- initialisation levels: each function records its position, main prints the order ---- */
static const char *order[8];
static int n_order;
static int note(const char *name) { order[n_order++] = name; return 0; }
static int pk1_a(void) { return note("PRE_KERNEL_1 priority 10"); }
static int pk1_b(void) { return note("PRE_KERNEL_1 priority 60"); }
static int pk2(void)   { return note("PRE_KERNEL_2 priority 10"); }
static int post(void)  { return note("POST_KERNEL priority 90"); }
static int app(void)   { return note("APPLICATION priority 10"); }
SYS_INIT(pk1_b, PRE_KERNEL_1, 60);
SYS_INIT(pk1_a, PRE_KERNEL_1, 10);
SYS_INIT(pk2, PRE_KERNEL_2, 10);
SYS_INIT(post, POST_KERNEL, 90);
SYS_INIT(app, APPLICATION, 10);

static void read_sensor(const struct device *dev)
{
    if (!device_is_ready(dev)) {
        printk("%s: not ready, the application skips it\n", dev->name);
        return;
    }
    struct sensor_value v;
    for (int i = 0; i < 3; i++) {
        sensor_sample_fetch(dev);
        sensor_channel_get(dev, SENSOR_CHAN_VOLTAGE, &v);
        printk("%s: sample %d = %d\n", dev->name, i, v.val1);
    }
}

int main(void)
{
    for (int i = 0; i < n_order; i++) {
        printk("init order %d: %s\n", i, order[i]);
    }
    read_sensor(DEVICE_DT_GET(DT_NODELABEL(vs0)));
    read_sensor(DEVICE_DT_GET(DT_NODELABEL(vs1)));
    return 0;
}
