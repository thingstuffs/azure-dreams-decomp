#include "common.h"
#include "town/scene/hooks.h"
#include "town/scene/hooks/position_pair_data.h"

/* Apply the selected position from a local copy of the five-entry template. */
void *select_scene_position_template_result(struct SceneObjectSet *request, s32 unused, s32 second_value)
{
    ScenePositionTemplate data_copy;

    data_copy = scene_template_position_entries;
    return update_entry_flags_and_get_response(data_copy.rows, scene_template_required_flags, request, second_value);
}
