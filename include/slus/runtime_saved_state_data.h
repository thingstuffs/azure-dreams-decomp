#ifndef SLUS_RUNTIME_SAVED_STATE_DATA_H
#define SLUS_RUNTIME_SAVED_STATE_DATA_H

#include "common.h"

/* Resident word saved to and restored from the runtime page at offset 0x3180. */
extern u32 saved_option_color;
extern u8 saved_option_draw_mode;

#endif
