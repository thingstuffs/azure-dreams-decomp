#include "common.h"
#include "town/scene/hooks.h"
#include "town/scene/hooks/position_pair_data.h"

/* Apply the selected position from a local copy of the five-entry template. */
void *dispatch_scene_request_with_template(struct SceneObjectSet *request, s32 unused, s32 second_value)
{
    ScenePositionTemplate data_copy;

    data_copy = scene_template_position_entries;
    return apply_entry_position(data_copy.rows, scene_template_required_flags, request, second_value);
}
