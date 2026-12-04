#include "common.h"
#include "dungeon/actor.h"

/* Cap and return the adjustment so the base plus adjustment stays within the limit. */
s32 cap_pending_actor_value_delta(ActorRecord *entry) {

    s16 adjustment;
    u8 base;
    u8 limit;
    __typeof__(limit - base) hoisted_1;

    adjustment = entry->hp_delta;
    base = entry->hp;
    limit = entry->max_hp;
    if ((s32)limit < (adjustment + base)) {
        hoisted_1 = limit - base;
        entry->hp_delta = hoisted_1;
    }
    return entry->hp_delta;
}
