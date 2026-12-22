#include "common.h"
#include "dungeon/actor.h"

/* Cap and return the adjustment so the base plus adjustment stays within the limit. */
s32 cap_pending_actor_value_delta(ActorRecord *actor) {

    s16 adjustment;
    u8 base;
    u8 limit;
    __typeof__(limit - base) hoisted_1;

    adjustment = actor->hp_delta;
    base = actor->hp;
    limit = actor->max_hp;
    if ((s32)limit < (adjustment + base)) {
        hoisted_1 = limit - base;
        actor->hp_delta = hoisted_1;
    }
    return actor->hp_delta;
}
