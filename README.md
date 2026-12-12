# Multi-camera IR control for Zephyr

A small C module for triggering cameras with an infrared LED. It supports
Nikon, Canon, Canon WL-DC100, Pentax, Olympus, Minolta, and Sony protocols.

The module uses a GPIO to generate the carrier and pulse timings. Calls block
while each command is transmitted; run them from a thread, not an interrupt
handler. GPIO timing can be stretched by interrupts or other system activity.

## Add the module

Add this repository to `ZEPHYR_EXTRA_MODULES` or `ZEPHYR_MODULES`, then enable
the module in the application configuration:

```conf
CONFIG_GPIO=y
CONFIG_CAM_IR=y
```

By default, delayed shutter uses a native model command when available.
Otherwise it waits 2000 ms and sends the normal shutter command. The fallback
interval can be changed with `CONFIG_CAM_IR_SHUTTER_DELAY_MS`.

## Use

Describe the IR LED in the devicetree and create a camera instance with the
matching model:

```c
#include <cam_ir.h>

static const struct cam_ir camera = {
	.led = GPIO_DT_SPEC_GET(DT_ALIAS(ir_led), gpios),
	.model = &cam_ir_nikon,
};

int main(void)
{
	int ret = cam_ir_init(&camera);

	if (ret < 0) {
		return ret;
	}

	return cam_ir_send(&camera, CAM_IR_SHUTTER);
}
```

Change the model pointer to `cam_ir_canon`, `cam_ir_canon_wldc100`,
`cam_ir_pentax`, `cam_ir_olympus`, `cam_ir_minolta`, or `cam_ir_sony` to
control another supported camera. Check whether a model implements an action
with `cam_ir_supports()`. Send `CAM_IR_SHUTTER_DELAYED`, `CAM_IR_FOCUS`,
`CAM_IR_VIDEO`, `CAM_IR_ZOOM_IN`, or `CAM_IR_ZOOM_OUT` where supported.
`cam_ir_send_percent()` sets the amount for step-based actions such as zoom.

See [samples/nikon](samples/nikon) for a complete Zephyr application. Change
the GPIO controller and pin in `app.overlay` to match your board and LED
driver circuit. Use a suitable transistor driver and current-limiting resistor
for the IR LED; do not drive a high-current LED directly from a GPIO.

## Add a camera model

Define `cam_ir_frame` values for the protocol's timings and bits, group them
into `cam_ir_command` entries, and assign those entries to a
`cam_ir_model.commands` action. Durations are in microseconds. A frame starts
with a mark and alternates mark and space; bit patterns are sent most
significant bit first. Use `carrier_khz` in a frame only when that frame needs
a different carrier from the model.

## Attribution and license

This is a C/Zephyr port of the camera protocols in MD_multiCameraIrControl,
originally based on multiCameraIrControl by Sebastian Setz. The source protocol
implementation is licensed under Creative Commons Attribution-NonCommercial-
ShareAlike 3.0 Unported (CC BY-NC-SA 3.0). See [LICENSE](LICENSE).
