#include "town/player/state.h"
#include "script_symbols.h"
#include "common.h"
#include "town/scene/script_hooks.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene.h"
#include "town/scene/state_data.h"

/* Set F_sbs07_pad29 and set the current entry's counter to two. */
void set_sbs07_pad29_and_counter_two(void) {
    set_script_flag_bit(F_sbs07_pad29);
    town_scene_root->event_data[town_scene_root->entry_index].status.library_responses_left = 2;
}
