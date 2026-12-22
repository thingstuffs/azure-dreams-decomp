#ifndef DUNGEON_OVL_7E71D800_H
#define DUNGEON_OVL_7E71D800_H
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "dungeon/effect/motion/target_easing_body.h"
#include "shared/game_work.h"
#include "sdk/libc.h"
#include "sdk/libgpu.h"
#include "dungeon/effect/particle.h"
#include "shared/vector.h"

/* Six scale settings selected by the directional attack timer. */
typedef UnsignedPair16 TargetSpriteScale;

extern TargetSpriteScale target_sprite_scale_pairs[6];
void func_80065770(void *, void *, void *, void *, void *, s32);

void move_effect_toward_target(TargetEasingEffectBody *motion, ObjectPosition *position, SpriteFrameState *visual);
void advance_effect_state_and_frame(DirectionalActorEffectBody *effect);
s32 render_linked_jittered_effect_strips(DirectionalActorEffectBody *node_data);
#endif
