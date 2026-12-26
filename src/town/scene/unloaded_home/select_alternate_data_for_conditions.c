#include "script_symbols.h"
#include "town/scene.h"
#include "common.h"
#include "town/player/state.h"
#include "town/scene/paired_scene_data.h"


/* Select alternate output data when condition 0x3F5 is clear and condition 0x14 is set. */
SceneObjectSet *select_alternate_data_for_conditions(s32 **out_data) {
    if (get_script_flag_mask(F_sbs01_pad00) == 0) {
        if (get_script_flag_mask(sn_open_sekkyo_end) != 0) {
            *out_data = get_data_pointer_1691_c;
            return 0;
        }
    }
    return paired_scene_first_object_sets;
}
