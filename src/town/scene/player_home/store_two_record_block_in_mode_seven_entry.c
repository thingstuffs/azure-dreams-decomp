#include "shared/town_event_state.h"
#include "common.h"
#include "town/scene.h"
#include "town/scene/player_home/spawn_lists_and_rank_offsets.h"

/* In selection mode 7, set the choice's two home spawns using the alternate and shared offsets and return 0.
 * Otherwise return 1. */
s32 store_two_record_block_in_mode_seven_entry(SceneObjectSet *set, s32 entry_index) {
    if (town_event_state->selection_mode == HOME_EVENT_RETURN_FAILED) {
        set->choices.rows[entry_index].spawn_entries = build_two_home_spawn_offsets();
        return 0;
    }
    return 1;
}
