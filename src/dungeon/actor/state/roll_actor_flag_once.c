#include "dungeon/actor/state.h"
#include "dungeon/system/random.h"
#include "shared/entity.h"
#include "shared/actor_property_flags.h"


/* Once per actor, roll flag 0x100 using its divisor. */
void roll_actor_flag_once(ActorRecord *body, s32 divisor) {
    s32 state_flags;
    u16 result_flags;

    state_flags = body->flags14;
    if (!(state_flags & ACTOR_ONCE_PER_TURN_DONE)) {
        body->flags14 = state_flags | ACTOR_ONCE_PER_TURN_DONE;
        if (((generate_random_value() & 0xFFFF) % divisor) != 0) {
            result_flags = body->action_state_flags;
            result_flags &= ~ACTION_ROLL_WON;
        } else {
            result_flags = body->action_state_flags;
            result_flags |= ACTION_ROLL_WON;
        }
        body->action_state_flags = result_flags;
    }
}
