#ifndef SLUS_RUNTIME_SAVED_STATE_DATA_H
#define SLUS_RUNTIME_SAVED_STATE_DATA_H

#include "common.h"

/* Copies of the option color and draw mode kept outside the game state, written back into its options when a restore
 * is requested. */
extern u32 saved_option_color;
extern u8 saved_option_draw_mode;

#endif
