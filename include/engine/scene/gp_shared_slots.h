#ifndef SLUS_GP_SHARED_SLOTS_H
#define SLUS_GP_SHARED_SLOTS_H

/* Present C interface; historical filename and TU boundary remain inferred. */
#include "shared/runtime_dispatch.h"
#include "common.h"


extern u16 scene_sprite_mode_word[5];
#include "engine/scene/sprite_slot_state.h"
#include "slus/data.h"
#include "engine/graphics.h"
#include "engine/scene.h"

static inline s32 shift10(s32 value)
{
    return value >> 10;
}

/* Swap draw buffers and update the animated coordinate history on a new display field. */


extern u8 scene_sprite_glyph_ids[14];
extern u8 scene_sprite_object_storage[];

/* Draw fourteen sprites with interpolated positions and pulsing color. */


#endif
