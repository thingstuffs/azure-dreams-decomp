#include "common.h"
#include "town/scene/hooks.h"
#include "town/scene/hooks/position_pair_data.h"

/* Looks up the selection in a local copy of scene_template_position_entries and returns its response. */
void *select_scene_position_template_result(struct SceneObjectSet *set, s32 unused, s32 person_id)
{
    ScenePositionTemplate data_copy;

    data_copy = scene_template_position_entries;
    return update_entry_flags_and_get_response(data_copy.rows, scene_template_required_flags, set, person_id);
}
