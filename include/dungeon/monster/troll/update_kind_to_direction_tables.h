#ifndef DUNGEON_OVL_D1CBC4_P02_H
#define DUNGEON_OVL_D1CBC4_P02_H
#include "common.h"
#include "dungeon/actor.h"
#include "shared/game_work.h"

extern void func_801604BC(ActorRecord *actor, ObjectPosition *context, SpriteFrameState *sprite, ActorRecord *state);
extern u8 troll_slot_d_form_13_wake_direction_frames[8];
extern u8 troll_slot_d_form_14_wake_direction_frames[8];
extern u8 troll_slot_d_form_15_wake_direction_frames[8];
extern u8 troll_slot_d_form_13_idle_direction_frames[8];
extern u8 troll_slot_d_form_14_idle_direction_frames[8];
extern u8 troll_slot_d_ranged_form_idle_direction_frames[8];
extern u8 troll_slot_d_form_13_dormant_direction_frames[8];
extern u8 troll_slot_d_form_14_dormant_direction_frames[8];
extern u8 troll_slot_d_ranged_form_dormant_direction_frames[8];

#include "engine/graphics/select_sprite_entry_api.h"
extern s32 update_actor_transform_from_parent(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, ActorRecord *);


void update_kind_13_to_15_direction_tables(ActorRecord *owner, ObjectPosition *context, SpriteFrameState *display_arg, ActorRecord *state_arg);
#endif
