#include "script_symbols.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "m2c_compat.h"
#include "town/player/script_flags.h"
#include "town/scene.h"
#include "town/scene/event.h"
#include "town/scene/flags.h"
#include "town/scene/position_entries.h"

extern ScenePositionEntry town_map_isaku_scene01_ok_response_entries[];
extern ScenePositionEntry town_map_isaku_scene01_not_ok_response_entries[];


/* Handles the conditional callback and selects data according to flag 0x1460. */
void select_isaku_scene01_response(TownObjectSet *context, s32 unused, s32 event_code) {
    void *selected_data;

    if ((event_code == 0x1E) && (check_callback_record_bytes(0xD, 1) != 0)) {
        town_scene_root->services->callback_078(0);
        set_script_flag_bit(Ftt_fkoya_isaku_scene01_ok);
        set_current_entry_script_flag();
    }

    if (get_script_flag_mask(Ftt_fkoya_isaku_scene01_ok) != 0) {
        selected_data = &town_map_isaku_scene01_ok_response_entries;
    } else {
        selected_data = &town_map_isaku_scene01_not_ok_response_entries;
    }
    apply_entry_position(selected_data, scene_dispatch_context, context, event_code);
}
