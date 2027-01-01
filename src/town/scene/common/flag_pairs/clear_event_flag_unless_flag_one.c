#include "common.h"
#include "script_symbols.h"
#include "shared/record_ptrs.h"
#include "shared/resident_resources.h"
#include "town/scene/flags.h"

/* Clears an event flag, except flag 1, which is never cleared. */
void clear_event_flag_unless_flag_one(s32 flag_id) {
    s32 word_index;
    TownResourceContext *context;

    if (flag_id != snf_truth) {
        context = town_scene_root;
        word_index = flag_id / 32;
        context->event_flags[word_index] = ~(1 << (flag_id - (word_index << 5))) & context->event_flags[word_index];
    }
}
