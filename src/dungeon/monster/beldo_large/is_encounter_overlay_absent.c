#include "common.h"
#include "dungeon/monster/beldo_large.h"
#include "dungeon/monster/beldo_large_overlay_object_data.h"

/* Tests the first or second encounter_object_slots entry for zero according to the selector. */
s32 is_encounter_overlay_absent(s32 use_second_word) {
    if (use_second_word != BELDO_OVERLAY_PRIMARY) {
        return encounter_object_slots[BELDO_OVERLAY_SECONDARY] == NULL;
    }
    return encounter_object_slots[BELDO_OVERLAY_PRIMARY] == NULL;
}
