#ifndef DUNGEON_MONSTER_METAL_H
#define DUNGEON_MONSTER_METAL_H

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"







void advance_metal_attack_animation(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);

extern u8 metal_attack_direction_frames[];
extern u8 metal_sleep_direction_frames[];

void D_80171248(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite);
void metal_action_resume_address(ActorRecord *body, ObjectPosition *position,
                                 SpriteFrameState *sprite, ActorRecord *actor);

#endif
