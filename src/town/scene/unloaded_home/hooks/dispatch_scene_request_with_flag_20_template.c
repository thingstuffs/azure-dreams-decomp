#include "town/scene/hooks.h"
#include "common.h"
#include "town/scene/position_entries.h"
#include "town/scene.h"

/* Apply the position template for the scene choice controlled by flag 20. */
void *get_response_from_local_rows_and_flags(struct SceneObjectSet *request, s32 unused, s32 selection)
{
    ScenePositionTemplate rows = flag_20_choice_position_template;

    return update_entry_flags_and_get_response(rows.rows, flag_20_choice_position_flags, request, selection);
}
