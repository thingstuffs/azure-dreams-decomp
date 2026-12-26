#ifndef DUNGEON_OVL_191284C_H
#define DUNGEON_OVL_191284C_H
#include "common.h"
#include "sdk/libgte_matrix.h"
#include "shared/gpu_packets.h"
#include "shared/game_work.h"
#include "dungeon/effect/spell_effect.h"
#include "dungeon/effect/particle/get_a_random_sign_either.h"
#include "sdk/libgte.h"
#include "dungeon/effect/sprite.h"
#include "sdk/libgpu.h"

/* Build textured strips and queue visible quads. */
void render_textured_effect_parts(BoltBurst *geometry, ObjectPosition *position, SpriteFrameState *sprite, s32 depth_offset);
/* Draw each linked effect with its own depth offset. */
s32 draw_linked_gap_effects(BoltBurst *body, ObjectPosition *position, SpriteFrameState *sprite);
#endif
