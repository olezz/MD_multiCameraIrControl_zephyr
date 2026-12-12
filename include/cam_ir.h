/*
 * Multi-camera IR control for Zephyr.
 * Based on multiCameraIrControl by Sebastian Setz and MD_multiCameraIrControl
 * by MajicDesigns. Licensed under CC BY-NC-SA 3.0.
 */
#ifndef CAM_IR_H_
#define CAM_IR_H_

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <zephyr/drivers/gpio.h>
#include <zephyr/sys/util.h>

enum cam_ir_action {
	CAM_IR_SHUTTER,
	CAM_IR_SHUTTER_DELAYED,
	CAM_IR_FOCUS,
	CAM_IR_VIDEO,
	CAM_IR_ZOOM_IN,
	CAM_IR_ZOOM_OUT,
	CAM_IR_ACTION_COUNT,
};

/*
 * A frame is a sequence of alternating mark and space durations, in
 * microseconds, beginning with a mark. Data bits are sent most-significant
 * bit first; each bit contributes two more alternating durations.
 */
struct cam_ir_frame {
	const uint32_t *head;
	size_t head_len;

	uint64_t data;
	uint8_t data_bits;
	uint32_t zero[2];
	uint32_t one[2];

	const uint32_t *tail;
	size_t tail_len;

	/* Zero uses the model's carrier frequency. */
	uint8_t carrier_khz;
};

struct cam_ir_command {
	const struct cam_ir_frame *frame;
	uint8_t repeat;          /* Zero means send once. */
	uint32_t repeat_gap_us;

	/* Optional proportional repeat, used by zoom commands. */
	const struct cam_ir_frame *step;
	uint8_t max_steps;
};

struct cam_ir_model {
	const char *name;
	uint8_t carrier_khz;
	const struct cam_ir_command *commands[CAM_IR_ACTION_COUNT];
};

struct cam_ir {
	struct gpio_dt_spec led;
	const struct cam_ir_model *model;
};

#define CAM_IR_HEAD(durations) \
	.head = (durations), .head_len = ARRAY_SIZE(durations)
#define CAM_IR_TAIL(durations) \
	.tail = (durations), .tail_len = ARRAY_SIZE(durations)

extern const struct cam_ir_model cam_ir_nikon;
extern const struct cam_ir_model cam_ir_canon;
extern const struct cam_ir_model cam_ir_canon_wldc100;
extern const struct cam_ir_model cam_ir_pentax;
extern const struct cam_ir_model cam_ir_olympus;
extern const struct cam_ir_model cam_ir_minolta;
extern const struct cam_ir_model cam_ir_sony;

/* Configure the LED GPIO. Returns zero or a negative errno. */
int cam_ir_init(const struct cam_ir *cam);

bool cam_ir_supports(const struct cam_ir *cam, enum cam_ir_action action);

/* Send an action; step-based actions such as zoom use 100 percent. */
int cam_ir_send(const struct cam_ir *cam, enum cam_ir_action action);

/* Send an action with a step-based amount from 0 to 100 percent. */
int cam_ir_send_percent(const struct cam_ir *cam, enum cam_ir_action action,
			uint8_t percent);

/* Send a custom frame, for camera protocols not included in the model list. */
int cam_ir_send_frame(const struct cam_ir *cam,
		      const struct cam_ir_frame *frame);

#endif /* CAM_IR_H_ */
