/*
 * Camera timings and codes from MD_multiCameraIrControl V2.1.0.
 * Add a model by defining its frames and assigning them to actions.
 */
#include <zephyr/sys/util.h>

#include <cam_ir.h>

/* Nikon, 40 kHz */
static const uint32_t nikon_shutter_timing[] = {
	2000, 27830, 390, 1580, 410, 3580, 400,
};
static const struct cam_ir_frame nikon_shutter_frame = {
	CAM_IR_HEAD(nikon_shutter_timing),
};
static const struct cam_ir_command nikon_shutter = {
	.frame = &nikon_shutter_frame,
};

const struct cam_ir_model cam_ir_nikon = {
	.name = "Nikon",
	.carrier_khz = 40,
	.commands = {
		[CAM_IR_SHUTTER] = &nikon_shutter,
	},
};

/*
 * Canon, 16 cycles of an approximately 45 kHz carrier on each mark.
 * Each cycle in the original protocol used 11 us high and 11 us low.
 */
static const uint32_t canon_shutter_timing[] = { 352, 7330, 352 };
static const uint32_t canon_delayed_timing[] = { 352, 5360, 352 };
static const struct cam_ir_frame canon_shutter_frame = {
	CAM_IR_HEAD(canon_shutter_timing),
	.carrier_khz = 45,
};
static const struct cam_ir_frame canon_delayed_frame = {
	CAM_IR_HEAD(canon_delayed_timing),
	.carrier_khz = 45,
};
static const struct cam_ir_command canon_shutter = {
	.frame = &canon_shutter_frame,
};
static const struct cam_ir_command canon_delayed = {
	.frame = &canon_delayed_frame,
};

const struct cam_ir_model cam_ir_canon = {
	.name = "Canon",
	.carrier_khz = 33,
	.commands = {
		[CAM_IR_SHUTTER] = &canon_shutter,
		[CAM_IR_SHUTTER_DELAYED] = &canon_delayed,
	},
};

/* Canon WL-DC100, 38 kHz */
static const uint32_t wldc100_head[] = { 9042, 4379 };
static const uint32_t wldc100_tail[] = { 599 };
static const struct cam_ir_frame wldc100_shutter_frame = {
	CAM_IR_HEAD(wldc100_head),
	.data = 0x538DF807,
	.data_bits = 32,
	.zero = { 600, 500 },
	.one = { 600, 1610 },
	CAM_IR_TAIL(wldc100_tail),
};
static const struct cam_ir_command wldc100_shutter = {
	.frame = &wldc100_shutter_frame,
};

const struct cam_ir_model cam_ir_canon_wldc100 = {
	.name = "Canon WL-DC100",
	.carrier_khz = 38,
	.commands = {
		[CAM_IR_SHUTTER] = &wldc100_shutter,
	},
};

/* Pentax, 38 kHz */
static const uint32_t pentax_shutter_timing[] = {
	13000, 3000,
	1000, 1000, 1000, 1000, 1000, 1000, 1000, 1000,
	1000, 1000, 1000, 1000, 1000, 1000,
};
static const uint32_t pentax_focus_timing[] = {
	13000, 3000,
	1000, 1000, 1000, 1000, 1000, 1000, 1000, 1000, 1000, 1000,
	1000, 3000,
	1000,
};
static const struct cam_ir_frame pentax_shutter_frame = {
	CAM_IR_HEAD(pentax_shutter_timing),
};
static const struct cam_ir_frame pentax_focus_frame = {
	CAM_IR_HEAD(pentax_focus_timing),
};
static const struct cam_ir_command pentax_shutter = {
	.frame = &pentax_shutter_frame,
};
static const struct cam_ir_command pentax_focus = {
	.frame = &pentax_focus_frame,
};

const struct cam_ir_model cam_ir_pentax = {
	.name = "Pentax",
	.carrier_khz = 38,
	.commands = {
		[CAM_IR_SHUTTER] = &pentax_shutter,
		[CAM_IR_FOCUS] = &pentax_focus,
	},
};

/* Olympus, 40 kHz */
static const uint32_t olympus_shutter_head[] = { 8972, 4384, 600 };
static const struct cam_ir_frame olympus_shutter_frame = {
	CAM_IR_HEAD(olympus_shutter_head),
	.data = 0x61DC807F,
	.data_bits = 32,
	.zero = { 488, 580 },
	.one = { 1600, 580 },
};
static const struct cam_ir_command olympus_shutter = {
	.frame = &olympus_shutter_frame,
};

static const uint32_t olympus_zoom_head[] = { 9000, 4500, 500 };
static const uint32_t olympus_zoom_tail[] = { 40000 };
static const uint32_t olympus_zoom_step_timing[] = {
	9000, 2000, 500, 96000,
};
static const struct cam_ir_frame olympus_zoom_step = {
	CAM_IR_HEAD(olympus_zoom_step_timing),
};
static const struct cam_ir_frame olympus_zoom_in_frame = {
	CAM_IR_HEAD(olympus_zoom_head),
	.data = 0x61DCC03F,
	.data_bits = 32,
	.zero = { 500, 500 },
	.one = { 1500, 500 },
	CAM_IR_TAIL(olympus_zoom_tail),
};
static const struct cam_ir_frame olympus_zoom_out_frame = {
	CAM_IR_HEAD(olympus_zoom_head),
	.data = 0x61DC40BF,
	.data_bits = 32,
	.zero = { 500, 500 },
	.one = { 1500, 500 },
	CAM_IR_TAIL(olympus_zoom_tail),
};
static const struct cam_ir_command olympus_zoom_in = {
	.frame = &olympus_zoom_in_frame,
	.step = &olympus_zoom_step,
	.max_steps = 52,
};
static const struct cam_ir_command olympus_zoom_out = {
	.frame = &olympus_zoom_out_frame,
	.step = &olympus_zoom_step,
	.max_steps = 70,
};

const struct cam_ir_model cam_ir_olympus = {
	.name = "Olympus",
	.carrier_khz = 40,
	.commands = {
		[CAM_IR_SHUTTER] = &olympus_shutter,
		[CAM_IR_ZOOM_IN] = &olympus_zoom_in,
		[CAM_IR_ZOOM_OUT] = &olympus_zoom_out,
	},
};

/* Minolta, 38 kHz */
static const uint32_t minolta_head[] = { 3750, 1890 };
static const struct cam_ir_frame minolta_shutter_frame = {
	CAM_IR_HEAD(minolta_head),
	.data = 0x58A70501,
	.data_bits = 33,
	.zero = { 456, 450 },
	.one = { 456, 1350 },
};
static const struct cam_ir_frame minolta_delayed_frame = {
	CAM_IR_HEAD(minolta_head),
	.data = 0x58A70401,
	.data_bits = 33,
	.zero = { 456, 450 },
	.one = { 456, 1350 },
};
static const struct cam_ir_command minolta_shutter = {
	.frame = &minolta_shutter_frame,
};
static const struct cam_ir_command minolta_delayed = {
	.frame = &minolta_delayed_frame,
};

const struct cam_ir_model cam_ir_minolta = {
	.name = "Minolta",
	.carrier_khz = 38,
	.commands = {
		[CAM_IR_SHUTTER] = &minolta_shutter,
		[CAM_IR_SHUTTER_DELAYED] = &minolta_delayed,
	},
};

/* Sony, 40 kHz. Each command frame is sent three times. */
static const uint32_t sony_head[] = { 2320, 650 };

#define SONY_FRAME(code) {                   \
	CAM_IR_HEAD(sony_head),              \
	.data = (code),                      \
	.data_bits = 20,                     \
	.zero = { 600, 650 },                \
	.one = { 1100, 650 },                \
}

static const struct cam_ir_frame sony_shutter_frame =
	SONY_FRAME(0xB4B8F);
static const struct cam_ir_frame sony_delayed_frame =
	SONY_FRAME(0xECB8F);
static const struct cam_ir_frame sony_video_frame =
	SONY_FRAME(0x12B8F);

static const struct cam_ir_command sony_shutter = {
	.frame = &sony_shutter_frame,
	.repeat = 3,
	.repeat_gap_us = 10000,
};
static const struct cam_ir_command sony_delayed = {
	.frame = &sony_delayed_frame,
	.repeat = 3,
	.repeat_gap_us = 10000,
};
static const struct cam_ir_command sony_video = {
	.frame = &sony_video_frame,
	.repeat = 3,
	.repeat_gap_us = 10000,
};

const struct cam_ir_model cam_ir_sony = {
	.name = "Sony",
	.carrier_khz = 40,
	.commands = {
		[CAM_IR_SHUTTER] = &sony_shutter,
		[CAM_IR_SHUTTER_DELAYED] = &sony_delayed,
		[CAM_IR_VIDEO] = &sony_video,
	},
};
