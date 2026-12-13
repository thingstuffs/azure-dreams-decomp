#ifndef DUNGEON_OVL_D16BC4_P02_H
#define DUNGEON_OVL_D16BC4_P02_H
#include "common.h"
#include "dungeon/actor.h"
#include "shared/game_work.h"

extern void func_801664BC(ActorRecord *actor, ObjectPosition *context, SpriteFrameState *sprite, ActorRecord *state);
extern u8 troll_slot_e_form_13_wake_direction_frames[8];
extern u8 troll_slot_e_form_14_wake_direction_frames[8];
extern u8 troll_slot_e_form_15_wake_direction_frames[8];
extern u8 troll_slot_e_form_13_idle_direction_frames[8];
extern u8 troll_slot_e_form_14_idle_direction_frames[8];
extern u8 troll_slot_e_ranged_form_idle_direction_frames[8];
extern u8 troll_slot_e_form_13_dormant_direction_frames[8];
extern u8 troll_slot_e_form_14_dormant_direction_frames[8];
extern u8 troll_slot_e_ranged_form_dormant_direction_frames[8];

#include "engine/graphics/select_sprite_entry_api.h"
extern s32 update_actor_transform_from_parent(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, ActorRecord *);


void update_direction_table_for_entity_kinds(ActorRecord *owner, ObjectPosition *context, SpriteFrameState *sprite_arg, ActorRecord *entity_arg);
#endif
