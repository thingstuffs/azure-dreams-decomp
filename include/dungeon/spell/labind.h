#ifndef DUNGEON_SPELL_LABIND_H
#define DUNGEON_SPELL_LABIND_H
struct ObjectPosition;
#include "dungeon/effect.h"
#include "dungeon/effect/sprite/unaligned_direction_steps.h"
#include "shared/sprite_frame_state.h"
struct GrowingTargetBurstBody;
void grow_and_fade_target_burst_sprite(struct GrowingTargetBurstBody *, struct ObjectPosition *, SpriteFrameState *);
struct GrowingTargetRipple;
void ramp_screen_ripple_brightness(struct GrowingTargetRipple *);
#endif
