#include "script_symbols.h"
#include "common.h"
#include "town/scene/mode_data.h"
#include "shared/record_ptrs.h"
#include "town/scene.h"
#include "shared/town_root.h"
#include "town/player/state.h"
#include "town/scene/event.h"
#include "town/scene/flags.h"
#include "town/scene/state_data.h"

/* Resets the progress state if the set's flag is up, then sets the row's flag and returns 1 when all conditions hold;
 * else reserves town stream 0x11 and returns 0. */
s32 clear_entry_flag_and_dispatch(SceneObjectSet *entity, s32 action_arg)
{
    s32 flag_id;

    flag_id = entity->entry_flag;
    scene_cell_dispatch_code = town_scene_root->event_data[town_scene_root->entry_index].progress.state;

    if (get_script_flag_mask(flag_id) != 0) {
        town_scene_root->event_data[town_scene_root->entry_index].progress.state = 0;
        flag_id = entity->entry_flag;
        scene_cell_dispatch_code = 0;
        clear_script_flag_bit(flag_id);
    }

    if (are_menu_pad_00_to_14_flags_set() != 0 && get_script_flag_mask(F_sbs14_pad19) != 0) {
        if (get_script_flag_mask(restaurant_entry_dispatch_guard_flag_id) == 0 && scene_cell_dispatch_code == 0) {
            clear_script_flag_bit(F_sbs14_pad19);
            set_indexed_entry_flag(entity, action_arg);
            return 1;
        }
    } else {
        set_script_flag_bit(F_sbs14_pad19);
    }

    invoke_callback_event_11();
    return 0;
}
