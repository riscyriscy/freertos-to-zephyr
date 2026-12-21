/* A driver in the shape of a Zephyr driver: a binding, one instance per devicetree node, init at a level,
 * and a subsystem API that applications call through struct device. */
#define DT_DRV_COMPAT handbook_vsensor

#include <zephyr/device.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/kernel.h>

struct vs_config {
    int32_t scale;
    bool fail_init;
};

struct vs_data {
    int32_t count;
    int32_t value;
};

static int vs_init(const struct device *dev)
{
    const struct vs_config *cfg = dev->config;

    printk("init %s: scale %d%s\n", dev->name, cfg->scale, cfg->fail_init ? ", returns -EIO" : "");
    return cfg->fail_init ? -EIO : 0;
}

static int vs_sample_fetch(const struct device *dev, enum sensor_channel chan)
{
    const struct vs_config *cfg = dev->config;
    struct vs_data *data = dev->data;

    if (chan != SENSOR_CHAN_ALL && chan != SENSOR_CHAN_VOLTAGE) {
        return -ENOTSUP;
    }
    data->value = ++data->count * cfg->scale;
    return 0;
}

static int vs_channel_get(const struct device *dev, enum sensor_channel chan, struct sensor_value *val)
{
    struct vs_data *data = dev->data;

    if (chan != SENSOR_CHAN_VOLTAGE) {
        return -ENOTSUP;
    }
    val->val1 = data->value;
    val->val2 = 0;
    return 0;
}

static DEVICE_API(sensor, vs_api) = {
    .sample_fetch = vs_sample_fetch,
    .channel_get = vs_channel_get,
};

#define VS_INIT(n)                                                                                 \
    static struct vs_data vs_data_##n;                                                             \
    static const struct vs_config vs_config_##n = {                                                \
        .scale = DT_INST_PROP(n, scale),                                                           \
        .fail_init = DT_INST_PROP(n, fail_init),                                                   \
    };                                                                                             \
    SENSOR_DEVICE_DT_INST_DEFINE(n, vs_init, NULL, &vs_data_##n, &vs_config_##n, POST_KERNEL,      \
                                 CONFIG_SENSOR_INIT_PRIORITY, &vs_api);

DT_INST_FOREACH_STATUS_OKAY(VS_INIT)
