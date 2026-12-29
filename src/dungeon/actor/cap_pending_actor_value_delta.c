#include "common.h"
#include "dungeon/actor.h"

/* Cap and return the adjustment so the base plus adjustment stays within the limit. */
s32 cap_hp_delta_at_max_hp(ActorRecord *actor) {

    s16 adjustment;
    u8 base;
    u8 limit;
    __typeof__(limit - base) missing_hp;

    adjustment = actor->creature.hp_delta;
    base = actor->creature.hp;
    limit = actor->creature.max_hp;
    if (limit < (adjustment + base)) {
        missing_hp = limit - base;
        actor->creature.hp_delta = missing_hp;
    }
    return actor->creature.hp_delta;
}
