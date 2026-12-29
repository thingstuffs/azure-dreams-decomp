#include "common.h"
#include "dungeon/monster/beldo_large.h"
#include "dungeon/monster/beldo_large_overlay_object_data.h"

/* Sets the selected overlay phase and clears its timer. */
void set_encounter_overlay_phase(s32 overlay_slot, s32 phase) {
    EncounterOverlayBody *overlay;

    if (overlay_slot == BELDO_OVERLAY_PRIMARY) {
        overlay = NODE_BODY(encounter_object_slots[BELDO_OVERLAY_PRIMARY]);
    } else {
        overlay = NODE_BODY(encounter_object_slots[BELDO_OVERLAY_SECONDARY]);
    }
    overlay->phase = phase;
    overlay->slide_timer = 0;
}
