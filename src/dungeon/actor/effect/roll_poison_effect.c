#include "shared/actor_status_ids.h"
#include "common.h"
#include "dungeon/system/random.h"
#include "dungeon/actor.h"
#include "dungeon/actor/effect.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor/state.h"

/* Tries to poison the actor: unless protected, rolls limit against its luck (a limit of 255 always passes). Returns 1
 * if the status update succeeds. */
s32 roll_poison_effect(ActorRecord *actor, s16 limit, s16 duration) {
    s32 signed_limit;
    s8 byte_duration = duration;
    s32 result;
    s32 dividend;
    s32 roll_or_slot;

    if (is_actor_poison_proof(actor) != 0) {
        result = 0;
        return result;
    }
    dividend = generate_random_value() & 0xFFFF;
    if (actor->creature.luck != 0) {
        roll_or_slot = dividend % actor->creature.luck;
    } else {
        roll_or_slot = 0;
    }

    result = limit << 16;
    signed_limit = result >> 16;
    result = roll_or_slot < signed_limit;
    if (result != 0 || signed_limit == (result = POISON_BYPASS_LUCK)) {
        roll_or_slot =
            set_or_clear_actor_status_slot(actor, STATUS_POISON, byte_duration) << 16;
        result = 1;
        if (roll_or_slot < 0) {
            result = 0;
            return result;
        }
    } else {
        result = 0;
    }
    return result;
}
