#include "town/data.h"
#include "town/player/script_flags.h"
#include "town/scene/record_actions.h"
#include "town/scene.h"

/* Check the row flag only while the scene gate is clear. */
s32 check_record_flag_if_unblocked(const SceneObjectSet *set)
{
    return get_script_flag_mask(scene_gate_script_flag) == 0 && get_script_flag_mask(set->entry_flag) != 0;
}
