#include "common.h"
#include "script_symbols.h"
#include "town/scene/flags.h"

#include "shared/record_ptrs.h"
#include "shared/town_root.h"

/* Sets the town event flag of the given index; index 0 is ignored. */
void set_event_flag_bit(s32 bit_index) {
    s32 word_index;
    TownResourceContext *context;

    if (bit_index != snf_false) {
        context = town_scene_root;
        word_index = bit_index / 32;
        context->event_flags[word_index] = (1 << (bit_index - word_index * 32)) | context->event_flags[word_index];
    }
}
