/* Settings on emulated flash (a boot counter and a sample period that survive a restart), and device
 * runtime power management on a virtual device. Runs on native_sim, whose flash is a file. */
#include <string.h>
#include <zephyr/kernel.h>
#include <zephyr/settings/settings.h>
#include <zephyr/pm/device.h>
#include <zephyr/pm/device_runtime.h>

/* ---- settings: the handler receives every stored name under "app" while settings_load() runs ---- */
static uint32_t boot_count;
static uint32_t period_ms = 100;          /* default, used when nothing is stored */

static int app_set(const char *name, size_t len, settings_read_cb read_cb, void *cb_arg)
{
    if (strcmp(name, "boot_count") == 0) {
        return read_cb(cb_arg, &boot_count, sizeof(boot_count)) < 0 ? -EIO : 0;
    }
    if (strcmp(name, "period_ms") == 0) {
        return read_cb(cb_arg, &period_ms, sizeof(period_ms)) < 0 ? -EIO : 0;
    }
    return -ENOENT;
}
SETTINGS_STATIC_HANDLER_DEFINE(app, "app", NULL, app_set, NULL, NULL);

/* ---- a virtual device with runtime power management ---- */
static int vdev_action(const struct device *dev, enum pm_device_action action)
{
    ARG_UNUSED(dev);
    switch (action) {
    case PM_DEVICE_ACTION_SUSPEND: printk("  vdev action: SUSPEND (clock gated)\n"); return 0;
    case PM_DEVICE_ACTION_RESUME:  printk("  vdev action: RESUME (clock running)\n"); return 0;
    default: return -ENOTSUP;
    }
}
static int vdev_init(const struct device *dev)
{
    /* the first state is ACTIVE; runtime PM takes over when the application enables it */
    (void)pm_device_runtime_enable(dev);
    return 0;
}
PM_DEVICE_DEFINE(vdev_pm, vdev_action);
DEVICE_DEFINE(vdev, "vdev", vdev_init, PM_DEVICE_GET(vdev_pm), NULL, NULL, POST_KERNEL, 50, NULL);

static const char *state_name(const struct device *dev)
{
    enum pm_device_state st;
    pm_device_state_get(dev, &st);
    return pm_device_state_str(st);
}

int main(void)
{
    int rc = settings_subsys_init();
    printk("settings_subsys_init: %d\n", rc);
    rc = settings_load();
    printk("loaded: boot_count %u, period_ms %u (rc %d)\n", boot_count, period_ms, rc);

    boot_count++;
    settings_save_one("app/boot_count", &boot_count, sizeof(boot_count));
    if (boot_count == 2) {
        period_ms = 250;
        settings_save_one("app/period_ms", &period_ms, sizeof(period_ms));
        printk("stored period_ms 250\n");
    }
    printk("saved boot_count %u\n", boot_count);

    const struct device *dev = DEVICE_GET(vdev);
    printk("vdev state after enabling runtime PM: %s\n", state_name(dev));
    pm_device_runtime_get(dev);
    printk("get 1: state %s\n", state_name(dev));
    pm_device_runtime_get(dev);
    printk("get 2: state %s (no second action)\n", state_name(dev));
    pm_device_runtime_put(dev);
    printk("put 1: state %s\n", state_name(dev));
    pm_device_runtime_put(dev);
    printk("put 2: state %s\n", state_name(dev));
    return 0;
}
