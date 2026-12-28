#ifndef DUNGEON_OVL_7E71D800_H
#define DUNGEON_OVL_7E71D800_H
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "dungeon/effect/motion/target_easing_body.h"
#include "shared/game_work.h"
#include "sdk/libc.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"
#include "dungeon/effect/particle.h"
#include "shared/vector.h"

/* Six scale settings selected by the directional attack timer. */
typedef UnsignedPair16 TargetSpriteScale;


void move_effect_toward_target(TargetEasingEffectBody *motion, ObjectPosition *position, SpriteFrameState *visual);
void animate_jittered_effect_strips(DirectionalActorEffectBody *effect);
s32 render_linked_jittered_effect_strips(DirectionalActorEffectBody *node_data);
#endif
