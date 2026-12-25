#include "script_symbols.h"
#include "common.h"
#include "town/scene.h"
#include "town/scene/event_lookup_data.h"
#include "town/player/state.h"
#include "town/scene/flags.h"
#include "town/scene/motion.h"
#include "town/scene/nico_house_scene_data.h"

#include "town/data.h"

/* Looks up an entry. Selector 0xB also sets the script flag of the current object set and may give the repeat response;
 * selector 0x1C gives its own script the first time. */
void *lookup_entry_with_selector_overrides(TownObjectSet *entry_id, s32 unused_arg, s32 selector)
{
    void *entry_data;
    u8 *entry_table;

    entry_table = nico_house_selector_override_entries;
    entry_data = apply_entry_position(entry_table, scene_event_lookup_context, entry_id, selector);
    if (selector == 0xB) {
        set_current_entry_script_flag();
        if (resolve_entry_flag(entry_table, entry_id, 0xB) != 0) {
            return nico_house_sero_repeat_response;
        }
        return entry_data;
    }
    if (selector == 0x1C) {
        if (get_script_flag_mask(F_sbs34_pad18) == 0) {
            set_script_flag_bit(F_sbs34_pad18);
            return nico_house_pad18_first_script;
        }
    }
    return entry_data;
}
