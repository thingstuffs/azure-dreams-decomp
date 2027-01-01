#include "script_symbols.h"
#include "town/data.h"
#include "town/scene.h"
#include "town/scene/map_entry_responses.h"
#include "town/player/script_flags.h"
#include "town/scene/record_actions.h"
#include "town/scene/event.h"
#include "town/scene/flags.h"
#include "town/scene/hooks/entry_buffer_data.h"
#include "town/scene/hooks.h"

s32 apply_entry_selfi_rescued(SceneObjectSet *set, s32 entry_index) {
    if (get_script_flag_mask(F_selfy_dungeon_tasuketa) != 0) {
        set_current_entry_script_flag();
    }
    return apply_choice_flag_if_unblocked(set, entry_index);
}

/* Complete choice array, including its terminal fallback record. */
SceneChoice square_progress_choices[6] = {
    { hide_previous_object_set_on_choice_failure, select_response_setting_nico_and_ghosh, town_map_nico_ghosh_spawn_entries, 3431, 0 },
    { apply_entry_selfi_rescued, get_shared_entry_buffer, town_map_default_spawn_entries, 3432, 0 },
    { forward_context_request_to_handler, select_response_checking_free_slots, town_map_free_slots_spawn_entries, 3433, 0 },
    { dispatch_entry_for_active_flags, get_shared_entry_buffer, town_map_default_spawn_entries, 3434, 0 },
    { hide_previous_object_set_on_choice_failure_b, select_sero_end_response, town_map_sero_end_spawn_entries, 3435, 0 },
    { return_zero_fn, get_shared_entry_buffer, town_map_default_spawn_entries, 0, 0 },
};
