#include "shared/actor_status_ids.h"
#include "common.h"
#include "dungeon/system/random.h"
#include "dungeon/actor/effect.h"
#include "dungeon/actor/object.h"

#include "dungeon/actor/status.h"

/* Rolls against the actor's luck and limit to set status slot 3, returning 1 on success. */
s32 roll_blind_effect(ActorRecord *actor, s16 limit, s16 byte_input) {
    s8 byte_value = byte_input;
    s32 dividend;
    s32 roll;

    if (has_blindness_protection(actor) != 0) {
        return 0;
    }
    dividend = generate_random_value() & 0xFFFF;
    if (actor->luck != 0) {
        roll = dividend % actor->luck;
    } else {
        roll = 0;
    }
    if (roll < limit || limit == 0xFF) {
        roll = (s16)set_or_clear_actor_status_slot(actor, STATUS_BLIND, byte_value);
        if (roll >= 0) {
            return 1;
        }
    }
    return 0;
}
