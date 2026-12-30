#include "shared/item_ids.h"
#include "town/scene/record_actions.h"
#include "town/scene/hospital_grid_responses.h"
#include "script_symbols.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene.h"
#include "shared/town_root.h"
#include "town/player/state.h"
#include "town/scene/motion.h"
#include "town/data.h"
#include "town/scene/position_entries.h"

/* With a healing herb held, call plt_carry_item_del_ext and set F_sbs16_pad07. Return the matched response once set,
 * else the unmatched. */
u8 *select_hospital_response_by_healing_herb(SceneObjectSet *set, s32 unused, s32 person_id) {
    TownServiceTable *callback_table;
    void *response;

    if (is_held_item(ITEM_KIND_HERB, ITEM_HEALING_HERB) != 0) {
        callback_table = town_scene_root->services;
        callback_table->plt_carry_item_del_ext(0);
        set_script_flag_bit(F_sbs16_pad07);
        response = update_entry_flags_and_get_response(hospital_grid_matched_response_entries,
                                                       hospital_position_required_flags, set, person_id);
    } else if (get_script_flag_mask(F_sbs16_pad07) == 0) {
        response = update_entry_flags_and_get_response(hospital_grid_unmatched_response_entries,
                                                       hospital_position_required_flags, set, person_id);
    } else {
        response = update_entry_flags_and_get_response(hospital_grid_matched_response_entries,
                                                       hospital_position_required_flags, set, person_id);
    }
    return response;
}
