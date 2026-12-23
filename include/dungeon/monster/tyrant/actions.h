#ifndef DUNGEON_MONSTER_TYRANT_ACTIONS_H
#define DUNGEON_MONSTER_TYRANT_ACTIONS_H

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

void choose_tyrant_move_direction(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *state);
s16 try_begin_tyrant_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *state);

/* ActorRecord.action_id of this monster; the values below 23 are in enum ActorState. */
enum TyrantState {
    TYRANT_STATE_GO_WILD = 0x17, /* two hops, then for a time it attacks anyone, its own side too */
};

#endif
