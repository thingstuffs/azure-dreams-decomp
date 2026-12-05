#ifndef DUNGEON_OVL_D28BC4_P02_H
#define DUNGEON_OVL_D28BC4_P02_H
#include "common.h"
#include "dungeon/actor.h"
#include "shared/game_work.h"

extern void func_801544BC(ActorRecord *actor, ObjectPosition *context, SpriteFrameState *sprite, ActorRecord *state);
extern u8 D_80157DC4[8];
extern u8 D_80157DCC[8];
extern u8 D_80157DD4[8];
extern u8 D_80157E24[8];
extern u8 D_80157E2C[8];
extern u8 troll_slot_b_ranged_form_idle_direction_frames[8];
extern u8 D_80157E54[8];
extern u8 D_80157E5C[8];
extern u8 troll_slot_b_ranged_form_dormant_direction_frames[8];

#include "engine/graphics/select_sprite_entry_api.h"
extern s32 update_actor_transform_from_parent(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, void *);


void update_kind_directional_tables(ActorRecord *owner, ObjectPosition *context, SpriteFrameState *display_arg, ActorRecord *state_arg);
#endif
