#include <errno.h>

#include <zephyr/kernel.h>

#include <cam_ir.h>

static bool cam_ir_is_valid(const struct cam_ir *cam)
{
	return cam != NULL && cam->model != NULL &&
	       cam->model->carrier_khz > 0 && cam->model->carrier_khz <= 500;
}

static int cam_ir_mark(const struct cam_ir *cam, uint32_t duration_us,
		       uint8_t carrier_khz)
{
	uint32_t half_period_us = 500U / carrier_khz;
	uint32_t period_us = 2U * half_period_us;
	uint32_t cycles = (duration_us + period_us / 2U) / period_us;

	for (uint32_t i = 0; i < cycles; i++) {
		int ret = gpio_pin_set_dt(&cam->led, 1);

		if (ret < 0) {
			(void)gpio_pin_set_dt(&cam->led, 0);
			return ret;
		}

		k_busy_wait(half_period_us);

		ret = gpio_pin_set_dt(&cam->led, 0);
		if (ret < 0) {
			return ret;
		}

		k_busy_wait(half_period_us);
	}

	return 0;
}

static int cam_ir_pulse(const struct cam_ir *cam, uint32_t duration_us,
			bool *mark_next, uint8_t carrier_khz)
{
	int ret;

	if (*mark_next) {
		ret = cam_ir_mark(cam, duration_us, carrier_khz);
	} else {
		k_busy_wait(duration_us);
		ret = 0;
	}

	if (ret == 0) {
		*mark_next = !*mark_next;
	}

	return ret;
}

int cam_ir_init(const struct cam_ir *cam)
{
	if (!cam_ir_is_valid(cam)) {
		return -EINVAL;
	}
	if (!gpio_is_ready_dt(&cam->led)) {
		return -ENODEV;
	}

	return gpio_pin_configure_dt(&cam->led, GPIO_OUTPUT_INACTIVE);
}

bool cam_ir_supports(const struct cam_ir *cam, enum cam_ir_action action)
{
	if (!cam_ir_is_valid(cam) || (unsigned int)action >= CAM_IR_ACTION_COUNT) {
		return false;
	}
	if (cam->model->commands[action] != NULL) {
		return true;
	}

	/* A delayed shutter falls back to delay + normal shutter. */
	return action == CAM_IR_SHUTTER_DELAYED &&
	       cam->model->commands[CAM_IR_SHUTTER] != NULL;
}

int cam_ir_send_frame(const struct cam_ir *cam,
		      const struct cam_ir_frame *frame)
{
	bool mark_next = true;
	uint8_t carrier_khz;
	int ret;

	if (!cam_ir_is_valid(cam) || frame == NULL || frame->data_bits > 64 ||
	    (frame->head_len > 0 && frame->head == NULL) ||
	    (frame->tail_len > 0 && frame->tail == NULL)) {
		return -EINVAL;
	}

	carrier_khz = frame->carrier_khz == 0
			      ? cam->model->carrier_khz
			      : frame->carrier_khz;
	if (carrier_khz > 500) {
		return -EINVAL;
	}

	ret = gpio_pin_set_dt(&cam->led, 0);
	if (ret < 0) {
		return ret;
	}

	for (size_t i = 0; i < frame->head_len; i++) {
		ret = cam_ir_pulse(cam, frame->head[i], &mark_next, carrier_khz);
		if (ret < 0) {
			(void)gpio_pin_set_dt(&cam->led, 0);
			return ret;
		}
	}

	for (int bit = (int)frame->data_bits - 1; bit >= 0; bit--) {
		const uint32_t *timing = ((frame->data >> bit) & 1U)
						 ? frame->one
						 : frame->zero;

		for (size_t i = 0; i < 2; i++) {
			ret = cam_ir_pulse(cam, timing[i], &mark_next, carrier_khz);
			if (ret < 0) {
				(void)gpio_pin_set_dt(&cam->led, 0);
				return ret;
			}
		}
	}

	for (size_t i = 0; i < frame->tail_len; i++) {
		ret = cam_ir_pulse(cam, frame->tail[i], &mark_next, carrier_khz);
		if (ret < 0) {
			(void)gpio_pin_set_dt(&cam->led, 0);
			return ret;
		}
	}

	return gpio_pin_set_dt(&cam->led, 0);
}

int cam_ir_send_percent(const struct cam_ir *cam, enum cam_ir_action action,
			uint8_t percent)
{
	const struct cam_ir_command *command;
	uint8_t repeats;
	int ret;

	if (!cam_ir_is_valid(cam) || (unsigned int)action >= CAM_IR_ACTION_COUNT) {
		return -EINVAL;
	}

	command = cam->model->commands[action];
	if (command == NULL && action == CAM_IR_SHUTTER_DELAYED) {
		command = cam->model->commands[CAM_IR_SHUTTER];
		if (command == NULL) {
			return -ENOTSUP;
		}
		k_msleep(CONFIG_CAM_IR_SHUTTER_DELAY_MS);
	}
	if (command == NULL || command->frame == NULL) {
		return -ENOTSUP;
	}

	repeats = command->repeat == 0 ? 1 : command->repeat;
	for (uint8_t i = 0; i < repeats; i++) {
		ret = cam_ir_send_frame(cam, command->frame);
		if (ret < 0) {
			return ret;
		}
		k_busy_wait(command->repeat_gap_us);
	}

	if (command->step != NULL) {
		uint32_t bounded_percent = percent > 100U ? 100U : percent;
		uint32_t steps = bounded_percent * command->max_steps / 100U;

		for (uint32_t i = 0; i < steps; i++) {
			ret = cam_ir_send_frame(cam, command->step);
			if (ret < 0) {
				return ret;
			}
		}
	}

	return 0;
}

int cam_ir_send(const struct cam_ir *cam, enum cam_ir_action action)
{
	return cam_ir_send_percent(cam, action, 100);
}
