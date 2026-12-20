#ifndef DUNGEON_OVL_1852800_H
#define DUNGEON_OVL_1852800_H
#include "common.h"
#include "shared/sprite_source.h"
#include "shared/sprite_frame_state.h"
struct S_func_81832800_1;
struct ObjectPosition;
struct HomingShrinkParticle;
struct HomingBrightenParticle;
struct StructA2;
void update_target_distortion_strike_spell(struct S_func_81832800_1 *, struct ObjectPosition *, SpriteFrameState *);
void update_shrinking_effect_sprite(struct HomingShrinkParticle *, struct ObjectPosition *, SpriteFrameState *);
void update_homing_brightening_effect(struct HomingBrightenParticle *, struct ObjectPosition *, SpriteFrameState *);
extern void (*const dungeon_1852800_entry)(struct S_func_81832800_1 *, struct ObjectPosition *, SpriteFrameState *);
extern SpriteSourceEntry homing_particle_sprite_entries[];
#endif
