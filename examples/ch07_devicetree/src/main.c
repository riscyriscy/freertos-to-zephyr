/* Reading the devicetree from C: every value below is resolved when the file is compiled. */
#include <zephyr/kernel.h>
#include <zephyr/devicetree.h>
#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>

#define USER DT_PATH(zephyr_user)
#define CONSOLE DT_CHOSEN(zephyr_console)

#if CASE == 1
/* An alias that no board or overlay defines: the macros that follow cannot expand */
static const struct gpio_dt_spec led = GPIO_DT_SPEC_GET(DT_ALIAS(led7), gpios);
#elif CASE == 2
/* uart1 exists, and an overlay sets its status to "disabled": no driver instance, no device object */
static const struct device *const uart1 = DEVICE_DT_GET(DT_NODELABEL(uart1));
#endif

int main(void)
{
    printk("user node: sample-period-ms %d, strobe-name \"%s\", thresholds %d %d %d\n",
           DT_PROP(USER, sample_period_ms), DT_PROP(USER, strobe_name),
           DT_PROP_BY_IDX(USER, thresholds, 0), DT_PROP_BY_IDX(USER, thresholds, 1),
           DT_PROP_BY_IDX(USER, thresholds, 2));
    printk("console node: %s at 0x%08x, current-speed %d, %d interrupts\n", DT_NODE_FULL_NAME(CONSOLE),
           (unsigned int)DT_REG_ADDR(CONSOLE), DT_PROP(CONSOLE, current_speed), DT_NUM_IRQS(CONSOLE));
    printk("alias led0 present: %d\n", DT_NODE_EXISTS(DT_ALIAS(led0)));
#if DT_NODE_HAS_PROP(USER, strobe_gpios)
    printk("strobe-gpios present\n");
#else
    printk("strobe-gpios absent: the code for it is not compiled\n");
#endif
    return 0;
}
