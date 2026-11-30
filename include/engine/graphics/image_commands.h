#ifndef ENGINE_GRAPHICS_IMAGE_COMMANDS_H
#define ENGINE_GRAPHICS_IMAGE_COMMANDS_H

#include "common.h"

void run_cd_image_commands(u32 *stream_ref, u8 *state, s32 execute);
void run_image_load_commands(s32 data_base, void *scratch);

#endif
