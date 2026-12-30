#include "shared/item_ids.h"
#include "script_symbols.h"
#include "common.h"
#include "town/scene/milestone_rewards.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/player/state.h"
#include "town/scene.h"

#include "town/data.h"

/* If the Blue Cape is held, sets the cape flags and returns Okami's event; else returns a later part of it once
 * F_sbs32_pad06 is set, or NULL. */
u8 *select_response_and_set_sbs32_flags(void) {
    if (is_held_item(ITEM_KIND_TOWN_ITEM, ITEM_BLUE_CAPE) != 0) {
        town_scene_root->services->plt_carry_item_del_ext(0);
        set_script_flag_bit(F_sbs32_pad02);
        set_script_flag_bit(F_sbs32_pad03);
        set_script_flag_bit(F_sbs32_pad04);
        set_script_flag_bit(F_sbs32_pad05);
        set_script_flag_bit(F_sbs32_pad06);
        clear_script_flag_bit(F_sbs32_pad25);
        return bar_okami_give_cape_event;
    }
    if (get_script_flag_mask(F_sbs32_pad06) != 0) {
        return bar_okami_give_cape_event + 0x21A;
    }
    return NULL;
}
