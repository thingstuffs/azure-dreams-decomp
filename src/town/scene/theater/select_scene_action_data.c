#include "town/data.h"
#include "town/scene/data_access.h"
#include "script_symbols.h"
#include "shared/town_pointees.h"
#include "town/scene/event.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/player/script_flags.h"
#include "town/scene.h"
#include "town/scene/theater_event_data.h"





/* Sets the theater's object sets; if F_sbs11_pad31 is set, picks the entry script by F_sbs11_pad28 and clears pad31,
 * else clears F_sbs11_pad33. */
void install_theater_sets_and_entry_script(void) {
    theater_active_sets = theater_object_sets;
    if (get_script_flag_mask(F_sbs11_pad31) != 0) {
        if (get_script_flag_mask(F_sbs11_pad28) != 0) {
            town_scene_root->position->default_script =
                &theater_scene_entry_default_script;
        } else {
            town_scene_root->position->default_script =
                &theater_scene_entry_alternate_default_script;
        }
        clear_script_flag_bit(F_sbs11_pad31);
        return;
    }
    clear_script_flag_bit(F_sbs11_pad33);
}
