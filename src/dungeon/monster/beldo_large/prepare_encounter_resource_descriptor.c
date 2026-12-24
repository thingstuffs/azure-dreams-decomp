#include "common.h"
#include "dungeon/monster/beldo_large.h"


#define INITIAL_VALUE ((s32)&D_04816000)

/* Sets the global word pair to a fixed value and nine times the input plus an offset. */
void *prepare_encounter_resource_descriptor(s32 input_value) {
    s32 *state_words = &beldo_encounter_cd_descriptor;

    /* BYTES: the value is the CD position word 0x04816000; as a number it is loaded with an OR in place of the addition. */
    state_words[0] = INITIAL_VALUE;
    state_words[1] = input_value * 9 + 0x30B2;
    return state_words;
}
