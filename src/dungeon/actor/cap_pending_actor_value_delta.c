#include "common.h"
#include "dungeon/actor.h"

/* Cap and return the adjustment so the base plus adjustment stays within the limit. */
s32 cap_hp_delta_at_max_hp(ActorRecord *actor) {

    s16 adjustment;
    u8 base;
    u8 limit;
    __typeof__(limit - base) hoisted_1;

    adjustment = actor->creature.hp_delta;
    base = actor->creature.hp;
    limit = actor->creature.max_hp;
    if (limit < (adjustment + base)) {
        hoisted_1 = limit - base;
        actor->creature.hp_delta = hoisted_1;
    }
    return actor->creature.hp_delta;
}
