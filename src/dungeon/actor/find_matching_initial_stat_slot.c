#include "common.h"

#include "engine/entity.h"
#include "dungeon/actor.h"

/* Finds a record slot matching an initial-stat value group, or returns -1. */
s16 find_actor_slot_by_initial_ability_group(ActorRecord *record) {
    s32 initial_index;
    s32 initial_ability;
    s32 slot;
    s32 ability_group;
    MonsterInitialStats *initial = &initialStatsTable[record->creature.species];

    for (initial_index = 0; initial_index < 3; initial_index++) {
        initial_ability = initial->abilities[initial_index].id & 0x7F;
        if ((initial_ability != 0) && (initial_ability < 46)) {
            ability_group = (initial_ability - 1) / 3;
            for (slot = 0; slot < 3; slot++) {
                if ((record->creature.abilities[slot].id != 0) &&
                    (ability_group == ((record->creature.abilities[slot].id - 1) / 3))) {
                    return slot;
                }
            }
        }
    }
    return -1;
}
