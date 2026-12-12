#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>

#include <cam_ir.h>

static const struct cam_ir camera = {
	.led = GPIO_DT_SPEC_GET(DT_ALIAS(ir_led), gpios),
	.model = &cam_ir_nikon,
};

int main(void)
{
	int ret = cam_ir_init(&camera);

	if (ret < 0) {
		printk("IR LED initialization failed: %d\n", ret);
		return ret;
	}

	while (1) {
		ret = cam_ir_send(&camera, CAM_IR_SHUTTER);
		if (ret < 0) {
			printk("IR shutter command failed: %d\n", ret);
		}
		k_msleep(5000);
	}
}
