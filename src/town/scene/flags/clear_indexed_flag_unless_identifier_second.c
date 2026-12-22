#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/resident_resources.h"
#include "town/scene/flags.h"


/* Clear the indexed flag unless its identifier is 1. */
void clear_indexed_flag_unless_identifier(s32 flag_id) {
    s32 word_index;
    TownResourceContext *context;

    if (flag_id != 1) {
        context = town_scene_root;
        word_index = flag_id / 32;
        context->event_flags[word_index] = ~(1 << (flag_id - (word_index << 5))) & context->event_flags[word_index];
    }
}
