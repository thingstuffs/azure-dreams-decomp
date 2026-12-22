#include "town/scene.h"
#include "town/scene/record_actions.h"
#include "town/scene/flags.h"
#include "town/scene/event.h"
#include "town/scene/hooks/entry_buffer_data.h"
#include "town/scene/hooks.h"
#include "town.h"
#include "town/data.h"

s32 flag_entry_if_record_eleven(TownObjectSet *entry, s32 entry_index) {
    s32 result;
    if (town_pair_table_has_first(11) == 0) {
        result = 0;
    } else {
        set_indexed_entry_flag(entry, entry_index);
        result = 1;
    }
    return result;
}

/* Complete choice array, including its terminal fallback record. */
TownSceneChoice square_record_choices[4] = {
    { func_8001822C, get_event_data_pointer, town_map_square_record_spawn_entries, 3473, 0 },
    { forward_data_and_value, select_context_data_with_flag_override, town_map_square_record_spawn_entries, 3474, 0 },
    { flag_entry_if_record_eleven, forward_values_to_fixed_data_handler, town_map_square_record_spawn_entries, 3475, 0 },
    { return_zero_fn, get_shared_entry_buffer, town_map_default_spawn_entries, 0, 0 },
};
