#include "script_symbols.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/player/script_flags.h"
#include "town/scene/state_data.h"

/* While F_sbs07_pad29 is set, take one from the current entry's counter, down to zero. */
void decrement_entry_counter_if_flag(void) {
    if (get_script_flag_mask(F_sbs07_pad29) != 0 &&
        town_scene_root->event_data[town_scene_root->entry_index].status.library_responses_left != 0) {
        town_scene_root->event_data[town_scene_root->entry_index].status.library_responses_left--;
    }
}
