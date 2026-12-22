#ifndef DUNGEON_MONSTER_TYRANT_ACTIONS_H
#define DUNGEON_MONSTER_TYRANT_ACTIONS_H

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

void choose_tyrant_move_direction(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *state);
s32 try_begin_tyrant_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *state);

/* ActorRecord.action_id of this monster; the values below 23 are in enum ActorState. */
enum TyrantState {
    TYRANT_STATE_HOP_TWICE = 0x17, /* hop on the spot twice, then get a timed status */
};

#endif
