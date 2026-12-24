#ifndef DUNGEON_MONSTER_DRAGON_TRANSITION_EFFECT_H
#define DUNGEON_MONSTER_DRAGON_TRANSITION_EFFECT_H

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

s16 try_monster_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void begin_monster_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

#endif
