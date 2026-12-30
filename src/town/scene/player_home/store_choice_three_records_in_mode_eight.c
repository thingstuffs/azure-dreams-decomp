#include "common.h"
#include "shared/town_event_state.h"
#include "town/scene.h"
#include "town/scene/player_home/spawn_lists_and_rank_offsets.h"

s32 store_choice_three_records_in_mode_eight(SceneObjectSet *set, s32 index)
{
    if (town_event_state->selection_mode == HOME_EVENT_RETURN_FAILED_EMPTY) {
        set->choices.rows[index].spawn_entries = build_three_home_spawn_offsets();
        return 0;
    }
    return 1;
}
