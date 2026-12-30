#include "shared/actor_status_ids.h"
#include "common.h"
#include "dungeon/system/random.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor.h"
#include "dungeon/actor/effect.h"

/* Unless protected, roll against the actor's luck and try to set paralysis. Return 1 only if the slot update
 * succeeds. */
s32 roll_paralysis_effect(ActorRecord *actor, s16 chance_limit, s16 duration) {
    s32 roll;
    u16 luck_roll;

    if (has_paralysis_protection(actor) != 0) {
        return 0;
    }
    roll = generate_random_value() & 0xFFFF;
    if (actor->creature.luck != 0) {
        luck_roll = roll % actor->creature.luck;
    } else {
        luck_roll = 0;
    }
    if (luck_roll < chance_limit || chance_limit == 255) {
        if (set_or_clear_actor_status_slot(actor, STATUS_PARALYSIS, duration) >= 0) {
            return 1;
        }
    }
    return 0;
}
