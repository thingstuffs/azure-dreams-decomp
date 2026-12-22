#include "town/player.h"
#include "town/scene.h"
#include "town/scene/flags.h"

s32 apply_entry_values_flag_at_fifteen(TownObjectSet *set, s32 entry_index) {
    if (get_town_state_count() >= 15) {
        set_current_entry_script_flag();
    }
    return apply_selected_entry_values(set, entry_index);
}
