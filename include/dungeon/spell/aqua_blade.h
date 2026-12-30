#ifndef DUNGEON_SPELL_AQUA_BLADE_H
#define DUNGEON_SPELL_AQUA_BLADE_H
#include "dungeon/effect/sprite/unaligned_direction_steps.h"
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
