#include "dungeon/actor/state.h"
#include "dungeon/system/random.h"
#include "shared/entity.h"
#include "shared/actor_property_flags.h"


/* Once per turn, rolls a one in divisor chance and keeps the result in ACTION_ROLL_WON. */
void roll_actor_flag_once(ActorRecord *body, s32 divisor) {
    s32 state_flags;
    u16 result_flags;

    state_flags = body->creature.property_flags;
    if (!(state_flags & ACTOR_ONCE_PER_TURN_DONE)) {
        body->creature.property_flags = state_flags | ACTOR_ONCE_PER_TURN_DONE;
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
