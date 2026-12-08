#include "script_symbols.h"
#include "common.h"
#include "town/scene/mode_data.h"
#include "town/scene/entry_requests.h"
#include "shared/record_ptrs.h"
#include "town.h"
#include "town/scene.h"
#include "shared/town_root.h"
#include "town/data.h"
#include "town/player/state.h"
#include "town/scene/service.h"
#include "town/scene/state_data.h"

extern void mark_indexed_records_8000(void *, u8 *);

/* Process the current cell value and clear it when the handler returns nonzero. */
s32 process_current_cell_and_clear(TownObjectSet *object, s32 entry_index) {
    u8 fallback_args[2] = { 2, 0xFF };
    s32 result;

    scene_cell_dispatch_code = ((TownEntryStatus *)town_scene_root->event_data)[town_scene_root->entry_index].state;
    result = apply_selected_entry_values(object, entry_index);

    if (result != 0) {
        if (get_script_flag_mask(F_sbs14_pad14) == 0) {
            clear_script_flag_bit(F_sbs14_pad08);
            clear_script_flag_bit(F_sbs14_pad09);
        }

        ((TownEntryStatus *)town_scene_root->event_data)[town_scene_root->entry_index].state = 0;
        scene_cell_dispatch_code = 0;
        set_scene_entry_flag_k();
    } else {
        mark_indexed_records_8000(scene_current_cell_pointer, fallback_args);
        call_scene_service_2f4_fixed();
    }

    return result;
}
