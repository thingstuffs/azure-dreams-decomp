#ifndef SLUS_GP_SHARED_SLOTS_H
#define SLUS_GP_SHARED_SLOTS_H

/* Present C interface; historical filename and TU boundary remain inferred. */
#include "shared/runtime_dispatch.h"
#include "common.h"


extern void *g_game_work[3];
extern u16 scene_sprite_mode_word[5];
extern s16 scene_sprite_wave_tick;
extern u16 scene_sprite_cached_mode;
extern u16 scene_sprite_fade_ticks;
extern u8 scene_sprite_last_field;
extern s16 scene_sprite_x_history[64];
extern s16 scene_sprite_y_history[64];
#include "engine/graphics.h"
#include "engine/scene.h"

static inline s32 shift10(s32 value)
{
    return value >> 10;
}

/* Swap draw buffers and update the animated coordinate history on a new display field. */


extern s16 scene_sprite_list_initialized;
extern void *scene_sprite_list_base;
extern s16 scene_sprite_wave_tick;
extern u16 scene_sprite_fade_ticks;
extern u8 scene_sprite_glyph_ids[14];
extern u8 scene_sprite_object_storage[];
extern s16 scene_sprite_x_history[64];
extern s16 scene_sprite_y_history[64];
extern void *g_game_work[3];

/* Draw fourteen sprites with interpolated positions and pulsing color. */


#endif
