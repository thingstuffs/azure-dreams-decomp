#include "common.h"
#include "dungeon/monster/beldo_large.h"


/* Restart the frame count of the secondary encounter object and move it to its next phase. */
void advance_blink_effect_phase(void) {
    SecondaryEncounterObjectBody *state;

    state = NODE_BODY(secondary_encounter_object);
    state->frame = 0;
    state->phase++;
}
