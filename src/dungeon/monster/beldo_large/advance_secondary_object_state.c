#include "common.h"
#include "dungeon/monster/beldo_large.h"


void advance_blink_effect_phase(void) {
    SecondaryEncounterObjectBody *blink_effect;

    blink_effect = NODE_BODY(secondary_encounter_object);
    blink_effect->frame = 0;
    blink_effect->phase++;
}
