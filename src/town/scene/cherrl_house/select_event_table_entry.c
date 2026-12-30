#include "town/scene/event_lookup_data.h"
#include "script_symbols.h"
#include "common.h"
#include "town/scene/state_data.h"
#include "shared/record_ptrs.h"
#include "town/scene/event.h"
#include "shared/town_root.h"
#include "town/player/state.h"
#include "town/scene/motion.h"
#include "town/scene.h"
#include "town/scene/event/cherrl_entry_positions.h"
#include "town/scene/position_entries.h"

/* Picks the fifth response table once F_cheriru_first_cheriru is set, else one of the first four at random, and
 * returns the speaker's entry. */
u8 *select_event_table_entry(SceneObjectSet *set, s32 unused, s32 person_id) {
    s32 pair_start;

    if (get_script_flag_mask(F_cheriru_first_cheriru) != 0) {
        pair_start = 4 * 2;
    } else {
        pair_start = (town_scene_root->services->rand_sn(4) & 3) * 2;
    }
    return update_entry_flags_and_get_response(&scene_event_entries_by_index[pair_start], scene_state_required_flags,
                                               set, person_id);
}
