#include "shared/actor_status_ids.h"
#include "common.h"
#include "dungeon/system/random.h"
#include "shared/record_ptrs.h"
#include "shared/entity.h"
#include "dungeon/actor/status.h"
#include "dungeon/monster/cyclone.h"

/*
 * Tries to give STATUS_ANOREXIA to an actor other than the player, less often the higher its luck. Returns 1 if it
 * took, else 0.
 */
s32 try_inflict_anorexia(ActorRecord *actor) {
    s32 roll;
    s32 divisor;
    s32 remainder;
    s16 luck_roll;

    if (actor == &dungeon_player_actor->actor) {
        return 0;
    }
    roll = generate_random_value() & 0xFFFF;
    if (actor->creature.luck != 0) {
        divisor = actor->creature.luck;
        remainder = roll % divisor;
        luck_roll = remainder;
    } else {
        luck_roll = 0;
    }
    if (luck_roll < 16) {
        if (set_or_clear_actor_status_slot(actor, STATUS_ANOREXIA,
                                           (actor->creature.level >> 2) + 32 + (generate_random_value() & 3)) >= 0) {
            return 1;
        }
    }
    return 0;
}
