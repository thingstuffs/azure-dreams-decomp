#include "shared/actor_status_ids.h"
#include "common.h"
#include "dungeon/system/random.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor.h"
#include "dungeon/actor/effect.h"

/* Roll the state's chance and, on a hit, apply effect 4 to it. */
s32 roll_paralysis_effect(ActorRecord *state, s16 value, s16 flag) {
    s32 roll;
    u16 chance;

    if (has_paralysis_protection(state) != 0) {
        return 0;
    }
    roll = generate_random_value() & 0xFFFF;
    if (state->luck != 0) {
        chance = roll % state->luck;
    } else {
        chance = 0;
    }
    if (chance < value || value == 255) {
        if ((s32)((u32)set_or_clear_actor_status_slot(state, STATUS_PARALYSIS, flag) << 16) >= 0) {
            return 1;
        }
    }
    return 0;
}
