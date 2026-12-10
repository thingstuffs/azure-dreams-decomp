#include "common.h"
#include "dungeon/monster/beldo_large.h"
#include "m2c_compat.h"


/* Clear the state value at 0x18 and increment the counter at 0x12. */
void advance_secondary_object_state(void) {
    SecondaryEncounterObjectBody *state;

    state = NODE_BODY(secondary_encounter_object);
    state->frame = 0;
    state->phase = state->phase + 1;
}
