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

extern void *is_pair_result_valid_b(SquareSceneEntry *, s32, s32); /* Unprototyped: uses the value as a pointer where the definition has an integer (or the reverse) */
extern void *invoke_handler_with_code_798(SquareSceneEntry *, s32, s32);
extern s32 return_zero_fn(void);

s32 apply_checked_entry_selfi_rescued(TownObjectSet *entry, s32 entry_index) {
    if (get_script_flag_mask(5000) != 0) {
        set_script_flag_bit(entry->entry_flag);
    }
    return process_checked_entry(entry, entry_index);
}

/* Complete choice array, including its terminal fallback record. */
TownSceneChoice square_flag_choices[17] = {
    { apply_record_value_when_enabled, get_shared_entry_buffer, town_map_default_spawn_entries, 3412, 0 },
    { apply_entry_and_write_flag_range, dispatch_through_table_bb_5_c, town_map_square_flag_spawn_entries, 3413, 0 },
    { apply_record_value_for_either_flag, dispatch_through_table_bb_64, town_map_square_flag_spawn_entries, 3414, 0 },
    { apply_checked_entry_selfi_rescued, select_kenka_override_data, town_map_square_flag_spawn_entries, 3415, 0 },
    { apply_entry_selfi_got_egg, get_shared_entry_buffer, town_map_default_spawn_entries, 3416, 0 },
    { forward_context_request_to_handler_b, dispatch_through_table_bb_74, town_map_square_flag_spawn_entries, 3417, 0 },
    { forward_context_request_to_handler_c, select_response_with_override, town_map_square_flag_spawn_entries, 3418, 0 },
    { forward_context_request_to_handler_d, is_pair_result_valid_b, town_map_square_flag_spawn_entries, 3419, 0 },
    { forward_context_request_to_handler_e, func_8001793C, town_map_square_flag_spawn_entries, 3420, 0 },
    { forward_context_request_to_handler_f, select_response_setting_slefy_talk, town_map_square_flag_spawn_entries, 3421, 0 },
    { apply_entry_selfi_all_talk, select_square_entry_or_fallback, town_map_square_flag_spawn_entries, 3422, 0 },
    { process_entry_with_exit_flag, func_80017B5C, town_map_square_flag_spawn_entries, 3423, 0 },
    { forward_context_request_to_handler_g, func_80017C34, town_map_square_flag_spawn_entries, 3424, 0 },
    { forward_context_request_to_handler_c_68, select_square_entry_or_alternate, town_map_square_flag_spawn_entries, 3425, 0 },
    { func_80017D74, get_shared_entry_buffer, town_map_default_spawn_entries, 3505, 0 },
    { apply_scene_entry_values, invoke_handler_with_code_798, town_map_square_flag_spawn_entries, 3426, 0 },
    { return_zero_fn, dispatch_through_table_bbc_4, town_map_square_flag_spawn_entries, 0, 0 },
};
