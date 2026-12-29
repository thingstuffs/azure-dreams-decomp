#include "shared/actor_status_ids.h"
#include "common.h"
#include "dungeon/system/random.h"
#include "dungeon/actor/effect.h"
#include "dungeon/actor/object.h"

#include "dungeon/actor/status.h"

/* Tries to blind the actor: unless protected, rolls limit against its luck (a limit of 255 always passes). Returns 1
 * if the status update succeeds. */
s32 roll_blind_effect(ActorRecord *actor, s16 limit, s16 duration) {
    s8 byte_duration = duration;
    s32 dividend;
    s32 roll_or_slot;

    if (has_blindness_protection(actor) != 0) {
        return 0;
    }
    dividend = generate_random_value() & 0xFFFF;
    if (actor->creature.luck != 0) {
        roll_or_slot = dividend % actor->creature.luck;
    } else {
        roll_or_slot = 0;
    }
    if (roll_or_slot < limit || limit == 0xFF) {
        roll_or_slot = set_or_clear_actor_status_slot(actor, STATUS_BLIND, byte_duration);
        if (roll_or_slot >= 0) {
            return 1;
        }
    }
    return 0;
}
