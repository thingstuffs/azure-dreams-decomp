#include "script_symbols.h"
#include "town/data.h"
#include "town/scene/hooks/entry_buffer_data.h"
#include "town/scene/map_entry_responses.h"
#include "town/scene/record_actions.h"
#include "town/scene.h"
#include "town/player/script_flags.h"
#include "town.h"
#include "town/scene/event.h"
#include "town/scene/entry_requests.h"
#include "town/scene/flags.h"
#include "town/scene/hooks.h"

s32 apply_checked_entry_selfi_rescued(SceneObjectSet *set, s32 entry_index) {
    if (get_script_flag_mask(F_selfy_dungeon_tasuketa) != 0) {
        set_script_flag_bit(set->entry_flag);
    }
    return apply_choice_flag_if_entry_flagged(set, entry_index);
}

/* Complete choice array, including its terminal fallback record. */
SceneChoice square_flag_choices[17] = {
    { mark_floor_reached_and_apply_choice, get_shared_entry_buffer, town_map_default_spawn_entries, 3412, 0 },
    { apply_entry_and_write_flag_range, dispatch_scene_alt_tables_f, town_map_square_flag_spawn_entries, 3413, 0 },
    { apply_choice_after_selfi_dungeon_outcome, dispatch_scene_alt_tables_g, town_map_square_flag_spawn_entries, 3414, 0 },
    { apply_checked_entry_selfi_rescued, select_kenka_override_data, town_map_square_flag_spawn_entries, 3415, 0 },
    { apply_entry_selfi_got_egg, get_shared_entry_buffer, town_map_default_spawn_entries, 3416, 0 },
    { forward_context_request_to_handler_b, dispatch_scene_alt_tables_h, town_map_square_flag_spawn_entries, 3417, 0 },
    { forward_context_request_to_handler_c, select_response_with_override, town_map_square_flag_spawn_entries, 3418, 0 },
    { forward_context_request_to_handler_d, select_response_with_override_b, town_map_square_flag_spawn_entries, 3419, 0 },
    { forward_context_request_to_handler_e, select_response_with_override_c, town_map_square_flag_spawn_entries, 3420, 0 },
    { forward_context_request_to_handler_f, select_response_setting_selfi_talk, town_map_square_flag_spawn_entries, 3421, 0 },
    { apply_entry_selfi_all_talk, select_square_entry_or_fallback, town_map_square_flag_spawn_entries, 3422, 0 },
    { apply_choice_marking_when_selfi_rescued, select_response_with_override_d, town_map_square_flag_spawn_entries, 3423, 0 },
    { forward_context_request_to_handler_g, select_response_with_override_e, town_map_square_flag_spawn_entries, 3424, 0 },
    { forward_square_pad48_choice_flag, select_square_entry_or_alternate, town_map_square_flag_spawn_entries, 3425, 0 },
    { mark_entry_and_apply_choice_if_unblocked, get_shared_entry_buffer, town_map_default_spawn_entries, 3505, 0 },
    { apply_scene_entry_values, select_response_with_second_flag_override, town_map_square_flag_spawn_entries, 3426, 0 },
    { return_zero_fn, dispatch_scene_alt_tables_i, town_map_square_flag_spawn_entries, 0, 0 },
};
