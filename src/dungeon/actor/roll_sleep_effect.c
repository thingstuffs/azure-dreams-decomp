#include "shared/actor_status_ids.h"
#include "common.h"
#include "dungeon/system/random.h"



#include "dungeon/actor/status.h"
#include "dungeon/actor.h"
#include "dungeon/actor/effect.h"

/* Try to put the actor to sleep: unless protected, roll half the chance against its luck (a chance of 255 always
 * passes). Return 1 on success. */
s32 roll_sleep_effect(ActorRecord *actor, s16 chance, s8 duration)
{
    s32 roll_or_chance;
    s16 luck;
    s16 half_chance;
    s32 remainder;

    if (has_sleep_protection(actor) != 0) {
        return 0;
    }

    roll_or_chance = generate_random_value() & 0xFFFF;
    if (actor->creature.luck != 0) {
        luck = actor->creature.luck;
        remainder = roll_or_chance % luck;
    } else {
        remainder = 0;
    }
    roll_or_chance = chance;
    half_chance = roll_or_chance / 2;
    if ((remainder < half_chance) || (roll_or_chance == SLEEP_CHANCE_MAGIC_BALL)) {
        if (set_or_clear_actor_status_slot(actor, STATUS_SLEEP, duration) >= 0) {
            return 1;
        }
    }
    return 0;
}

