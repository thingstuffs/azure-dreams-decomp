#ifndef DUNGEON_SPELL_LASLEEP_CLIPPED_SPRITE_WAVE_RENDERING_H
#define DUNGEON_SPELL_LASLEEP_CLIPPED_SPRITE_WAVE_RENDERING_H
#include "common.h"
#include "slus/data.h"
#include "sdk/libgte.h"
#include "shared/scratchpad.h"
#include "shared/game_work.h"
#include "shared/gpu_packets.h"
#include "sdk/libgpu.h"
#include "shared/vector.h"

/* Draw the scanline effect and restore its clipping rectangle. */
struct OrbChildEffect;
void draw_rotated_effect_quads(SignedPair16 *screen_pos, struct OrbChildEffect *effect, u32 *ordering_tag,
                               u32 draw_mode);
void draw_effect_and_restore_clip(struct OrbChildEffect *ramp, GpuRectBuffer *clip_rect, SignedPair16 *screen_pos,
                                  u16 clear_rect, s16 draw_mode);
#endif
