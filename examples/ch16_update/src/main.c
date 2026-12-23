/* An application under MCUboot confirms its own image after its checks pass. */
#include <zephyr/kernel.h>
#include <zephyr/dfu/mcuboot.h>

static bool self_test(void)
{
    return true;    /* the product's checks of peripherals, network and sensors go here */
}

int main(void)
{
    printk("image confirmed at start: %d\n", boot_is_img_confirmed());

    if (!boot_is_img_confirmed() && self_test()) {
        int rc = boot_write_img_confirmed();

        printk("confirm returned %d, confirmed now: %d\n", rc, boot_is_img_confirmed());
    }
    return 0;
}
