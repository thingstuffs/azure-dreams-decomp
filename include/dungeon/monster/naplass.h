#ifndef DUNGEON_MONSTER_NAPLASS_H
#define DUNGEON_MONSTER_NAPLASS_H

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"



void advance_move_action_particles(ActorRecord *action, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

extern u8 naplass_slot_f_direction_frames[];
extern u8 naplass_slot_f_sleep_direction_frames[];
extern u8 naplass_wake_mid_direction_frames[];
extern u8 naplass_wake_finish_direction_frames[];
extern u8 naplass_wake_effect_direction_frames[];

extern u8 naplass_frame_set_4[8];
extern u8 naplass_object_callback[];
extern s32 naplass_slot_f_action_callback;

extern u8 D_80173EC0[0x10];

#endif
