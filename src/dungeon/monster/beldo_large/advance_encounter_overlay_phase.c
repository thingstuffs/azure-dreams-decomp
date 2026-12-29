#include "common.h"
#include "dungeon/monster/beldo_large.h"
#include "dungeon/monster/beldo_large_overlay_object_data.h"

/* Increments the selected state counter and clears its timer. */
void advance_encounter_overlay_phase(s32 state_selector) {
    EncounterOverlayBody *state_nonzero;

    if (state_selector == BELDO_OVERLAY_PRIMARY) {
        EncounterOverlayBody *state_zero;

        state_zero = NODE_BODY(encounter_object_slots[BELDO_OVERLAY_PRIMARY]);
        state_zero->slide_timer = 0;
        state_zero->phase++;
        return;
    }

    state_nonzero = NODE_BODY(encounter_overlay_object[0]);
    state_nonzero->slide_timer = 0;
    state_nonzero->phase++;
}
