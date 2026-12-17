#ifndef DUNGEON_MONSTER_BATTNEL_H
#define DUNGEON_MONSTER_BATTNEL_H

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

/* Monster-owned imports; preserve their registered declaration contracts. */
extern u8 battnel_direction_frames[];



void update_battnel_recoil(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);

extern u8 battnel_slot_c_direction_frames[];
extern u8 battnel_slot_c_sleep_direction_frames[];
void D_8015EA30(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite);
extern u8 battnel_slot_d_direction_frames[];
extern u8 battnel_slot_d_sleep_direction_frames[];
extern u8 battnel_slot_f_direction_frames[];
extern u8 battnel_slot_f_sleep_direction_frames[];
extern u8 battnel_attack_recover_direction_frames[];
extern u8 battnel_idle_transition_direction_frames[];
extern u8 battnel_hurt_direction_frames[];
extern u8 battnel_defeat_direction_frames[];
extern u8 battnel_attack_direction_frames[];
extern u8 battnel_spell_direction_frames[];
extern u8 battnel_sleep_direction_frames[];

void update_battnel_turn_action(ActorRecord *actor, ObjectPosition *context, SpriteFrameState *sprite, ActorRecord *status);

void D_80158A30(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite);
void D_8016AA30(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite);

#endif
