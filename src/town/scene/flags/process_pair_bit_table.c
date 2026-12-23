/* The same code as func_808813CC, linked at another address. */
#include "town/shop/state.h"
#include "town/scene/entry_flag_queries.h"
#include "common.h"
#include "town/scene/flags.h"


/* Process the pair of 16-bit table entries at byte offset four. */
void process_pair_16_bit_table(void) {
    s32 pair;

    for (pair = 1; pair < 2; pair++) {
        clear_indexed_flag(devkit_scene_flag_pairs[pair][0]);
        clear_indexed_flag(devkit_scene_flag_pairs[pair][1]);
    }
}
