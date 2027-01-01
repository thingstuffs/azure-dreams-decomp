#include "script_symbols.h"
#include "town/scene.h"
#include "town/player/script_flags.h"
#include "town/scene/record_actions.h"
#include "town/scene/flags.h"
#include "town/scene/hooks/entry_buffer_data.h"
#include "town/scene/hooks.h"
#include "town/data.h"

s32 apply_entry_mia_bikou_start(SceneObjectSet *set, s32 entry_index) {
    if (get_script_flag_mask(Ft_s07_mia_bikou_start) != 0) {
        set_current_entry_script_flag();
    }
    return apply_choice_flag_if_unblocked(set, entry_index);
}

/* Complete choice array, including its terminal fallback record. */
SceneChoice square_gate_choices[4] = {
    { apply_entry_mia_bikou_start, get_shared_entry_buffer, town_map_default_spawn_entries, 3463, 0 },
    { advance_mia_bikou_counter, get_shared_entry_buffer, town_map_default_spawn_entries, 3464, 0 },
    { return_zero_fn, select_response_for_player_or_other, town_map_square_gate_spawn_entries, 3465, 0 },
    { return_zero_fn, get_shared_entry_buffer, town_map_default_spawn_entries, 0, 0 },
};
