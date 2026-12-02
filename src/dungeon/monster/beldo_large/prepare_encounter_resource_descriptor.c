#include "common.h"
#include "dungeon/monster/beldo_large.h"


#define INITIAL_VALUE ((s32)&D_04816000)

/* Sets the global word pair to a fixed value and nine times the input plus an offset. */
void *prepare_encounter_resource_descriptor(s32 input_value) {
    s32 word_value;
    s32 *state_words;

    beldo_encounter_cd_descriptor = INITIAL_VALUE;
    word_value = beldo_encounter_cd_descriptor;

    state_words = &beldo_encounter_cd_descriptor;

    word_value = (input_value * 9) + 0x30B2;
    state_words[1] = word_value;
    return state_words;
}
