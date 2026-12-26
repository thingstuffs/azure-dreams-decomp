#ifndef DUNGEON_OVL_199C800_H
#define DUNGEON_OVL_199C800_H
#include "modules/dungeon_native_abi.h"
#include "dungeon/actor/motion.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
struct RisingLandingEffectBody;
struct TimedSpellBody;
void update_aqua_blade_spell(struct TimedSpellBody *body, ObjectPosition *position);
void update_homing_trail_particle(struct RisingLandingEffectBody *, ObjectPosition *, SpriteFrameState *);
void move_sprite_until_animation_ends(struct RisingLandingEffectBody *, ObjectPosition *, SpriteFrameState *);

#endif
