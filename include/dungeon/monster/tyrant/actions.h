#ifndef DUNGEON_MONSTER_TYRANT_ACTIONS_H
#define DUNGEON_MONSTER_TYRANT_ACTIONS_H

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

void choose_tyrant_move_direction(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *state);
s32 try_begin_tyrant_attack(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *state);

#endif
