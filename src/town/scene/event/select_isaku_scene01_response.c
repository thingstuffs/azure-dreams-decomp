#include "shared/town_person_ids.h"
#include "shared/item_ids.h"
#include "script_symbols.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/player/script_flags.h"
#include "town/scene.h"
#include "town/scene/event.h"
#include "town/scene/flags.h"
#include "town/scene/position_entries.h"
#include "town/scene/map_entry_responses.h"



/* Handles the conditional callback and selects data according to flag 0x1460. */
void *select_isaku_scene01_response(SceneObjectSet *set, s32 unused, s32 person_id) {
    void *selected_data;

    if ((person_id == TOWN_PERSON_ISSAC) && (is_held_item(ITEM_KIND_TOWN_ITEM, ITEM_GURUS_POT) != 0)) {
        town_scene_root->services->plt_carry_item_del_ext(0);
        set_script_flag_bit(Ftt_fkoya_isaku_scene01_ok);
        set_current_entry_script_flag();
    }

    if (get_script_flag_mask(Ftt_fkoya_isaku_scene01_ok) != 0) {
        selected_data = &town_map_isaku_scene01_ok_response_entries;
    } else {
        selected_data = &town_map_isaku_scene01_not_ok_response_entries;
    }
    return apply_entry_position(selected_data, scene_dispatch_context, set, person_id);
}
