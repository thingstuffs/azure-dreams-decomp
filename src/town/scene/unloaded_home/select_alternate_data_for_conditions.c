#include "script_symbols.h"
#include "town/scene.h"
#include "common.h"
#include "town/player/state.h"
#include "town/scene/paired_scene_data.h"


/* Return paired_scene_first_object_sets; if F_sbs01_pad00 is clear and sn_open_sekkyo_end set, return 0 and fill
 * getter_out instead. */
SceneObjectSet *select_first_paired_sets_by_pad00_and_sekkyo_end(SceneObjectSet *(**getter_out)(void)) {
    if (get_script_flag_mask(F_sbs01_pad00) == 0) {
        if (get_script_flag_mask(sn_open_sekkyo_end) != 0) {
            *getter_out = get_data_pointer_1691_c;
            return 0;
        }
    }
    return paired_scene_first_object_sets;
}
