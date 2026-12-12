#include "common.h"
#include "dungeon/monster/beldo_large.h"
#include "dungeon/monster/beldo_large_overlay_object_data.h"

/* Sets the selected overlay phase and clears its timer. */
void set_encounter_overlay_phase(s32 state_selector, s16 value) {
    EncounterOverlayBody *overlay;

    if (state_selector == 0) {
        overlay = NODE_BODY(encounter_object_slots[0]);
    } else {
        overlay = NODE_BODY(encounter_object_slots[1]);
    }
    overlay->phase = value;
    overlay->slide_timer = 0;
}
