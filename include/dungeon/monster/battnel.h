#ifndef DUNGEON_MONSTER_BATTNEL_H
#define DUNGEON_MONSTER_BATTNEL_H

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

/* Monster-owned imports; preserve their registered declaration contracts. */
extern u8 battnel_direction_frames[];



void update_battnel_recoil(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);

extern u8 D_8015BD0C[];
extern u8 D_8015BD4C[];
extern u8 D_8015EA30[];
extern u8 D_80161D0C[];
extern u8 D_80161D4C[];
extern u8 D_8016DD0C[];
extern u8 D_8016DD4C[];
extern u8 D_80173D04[];
extern u8 D_80173D14[];
extern u8 D_80173D1C[];
extern u8 D_80173D24[];
extern u8 D_80173D34[];
extern u8 D_80173D3C[];
extern u8 D_80173D4C[];

void update_battnel_turn_action(ActorRecord *actor, ObjectPosition *context, SpriteFrameState *sprite, ActorRecord *status);

extern u8 D_80158A30[];
extern u8 D_8016AA30[];

#endif
