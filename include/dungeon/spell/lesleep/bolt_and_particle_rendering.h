#ifndef DUNGEON_SPELL_LESLEEP_BOLT_AND_PARTICLE_RENDERING_H
#define DUNGEON_SPELL_LESLEEP_BOLT_AND_PARTICLE_RENDERING_H
#include "common.h"
#include "sdk/libgte_matrix.h"
#include "shared/gpu_packets.h"
#include "shared/game_work.h"
#include "dungeon/effect/spell_effect.h"
#include "dungeon/spell/lasleep/orb_trail_and_scatter.h"
#include "sdk/libgte.h"
#include "dungeon/effect/sprite.h"
#include "sdk/libgpu.h"

/* Build textured strips and queue visible quads. */
void draw_textured_effect_parts(BoltBurst *geometry, ObjectPosition *position, SpriteFrameState *sprite,
                                s32 depth_offset);
/* Draw each linked effect with its own depth offset. */
s32 draw_linked_bolt_bursts(BoltBurst *body, ObjectPosition *position, SpriteFrameState *sprite);
#endif
