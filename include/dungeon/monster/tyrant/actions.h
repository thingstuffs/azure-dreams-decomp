#ifndef DUNGEON_MONSTER_TYRANT_ACTIONS_H
#define DUNGEON_MONSTER_TYRANT_ACTIONS_H

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

void choose_tyrant_move_direction(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
s16 try_begin_tyrant_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

/* ActorRecord.action_state_flags of this monster. */
#define TYRANT_PLAYER_SIDE 0x4000 /* appeared on the player's side; it returns there when TYRANT_WILD ends */
#define TYRANT_WILD 0x8000 /* attacks anyone, its own side too */

/* ActorRecord.action_id of this monster; the values below 23 are in enum ActorState. */
enum TyrantState {
    TYRANT_STATE_GO_WILD = 0x17, /* up to two hops while on screen, then for 8 to 15 turns, or until its MP run out, it
                                  * attacks anyone, its own side too */
};
void begin_tyrant_go_wild(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *actor);

#endif
