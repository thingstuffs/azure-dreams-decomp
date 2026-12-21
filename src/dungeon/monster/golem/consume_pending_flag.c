#include "dungeon/monster/golem.h"


/* Requires and clears the object flag at 0xAE, then clears record bit 30. */
s32 consume_pending_flag(ActorRecord *body, ActorRecord *flag_record) {
    if (body->tail.scratch.golem.action.parts.effect_state) {
        body->tail.scratch.golem.action.parts.effect_state = 0;

        flag_record->flags14 = flag_record->flags14 & 0xBFFFFFFF;
        return 1;
    }
    return 0;
}
