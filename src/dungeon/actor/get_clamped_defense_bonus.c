#include "common.h"
#include "shared/entity.h"
#include "dungeon/actor.h"

/* Return the adjusted value clamped to the range 0 through 99. */
s16 get_clamped_defense_bonus(ActorRecord *entity) {
    s16 adjusted_value;

    adjusted_value = entity->creature.defense_bonus;
    if (entity->creature.shield != NULL) {
        adjusted_value += entity->creature.shield->amount;
    }
    if (adjusted_value < 0) {
        adjusted_value = 0;
    }
    if (adjusted_value >= 100) {
        adjusted_value = 99;
    }
    return adjusted_value;
}
