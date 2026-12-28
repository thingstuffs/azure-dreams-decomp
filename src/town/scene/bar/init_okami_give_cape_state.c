#include "shared/item_ids.h"
#include "script_symbols.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"
#include "town/scene/resource.h"
#include "town/player/state.h"
#include "town/scene.h"
#include "town/scene/entry_requests.h"



#include "town/data.h"


/* If the player carries the Blue Cape, sets up Okami's cape event: sets its flags and makes it the default script. */
void init_okami_give_cape_state(void) {
    s32 resource_id;

    resource_id = find_carried_item_index(ITEM_KIND_TOWN_ITEM, ITEM_BLUE_CAPE);
    if (resource_id != -1) {
        remove_carried_item_and_compact_list(resource_id);
        set_script_flag_bit(F_sbs32_pad02);
        set_script_flag_bit(F_sbs32_pad03);
        set_script_flag_bit(F_sbs32_pad04);
        set_script_flag_bit(F_sbs32_pad05);
        set_script_flag_bit(F_sbs32_pad06);
        set_script_flag_bit(F_okami_give_cape);
        clear_script_flag_bit(F_sbs32_pad25);
        town_scene_root->position->default_script = bar_okami_give_cape_event;
    }
}
