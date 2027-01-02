#include "town/scene.h"
#include "town/scene/record_actions.h"
#include "town/scene/flags.h"
#include "town/scene/event.h"
#include "town/scene/hooks/entry_buffer_data.h"
#include "town/scene/hooks.h"
#include "town.h"
#include "town/data.h"
#include "shared/town_building_ids.h"

s32 set_choice_flag_if_theater_built(SceneObjectSet *set, s32 entry_index) {
    s32 result;
    if (is_building_in_slot_first_byte(TOWN_BUILDING_THEATER) == 0) {
        result = 0;
    } else {
        set_indexed_choice_flag(set, entry_index);
        result = 1;
    }
    return result;
}

/* Complete choice array, including its terminal fallback record. */
SceneChoice square_record_choices[4] = {
    { apply_entry_values_flag_at_floor_10_c, get_event_data_pointer, town_map_square_record_spawn_entries, 3473, 0 },
    { forward_unblocked_choice_h, select_town_map_theater_build_response, town_map_square_record_spawn_entries, 3474, 0 },
    { set_choice_flag_if_theater_built, dispatch_scene_alt_tables_j, town_map_square_record_spawn_entries, 3475, 0 },
    { return_zero_fn, get_shared_entry_buffer, town_map_default_spawn_entries, 0, 0 },
};
