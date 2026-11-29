#ifndef DUNGEON_MONSTER_KEWNE_UNCACHED_H
#define DUNGEON_MONSTER_KEWNE_UNCACHED_H

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"



struct ObjectNodeHeader;
void func_801753DC(struct ObjectNodeHeader *source, s16 *source_facing);

void update_jump_movement_and_landing(ActorRecord *jump, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void update_staged_movement_height_and_animation(ActorRecord *motion, ObjectPosition *velocity, SpriteFrameState *sprite, ActorRecord *actor);

void advance_kewne_uncached_leap_attack(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *object, ActorRecord *actor);

#endif
