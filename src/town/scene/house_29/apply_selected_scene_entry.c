#include "town/data.h"
#include "town/scene/house_29/apply_selected_scene_entry.h"
#include "town/scene/motion.h"
#include "town/scene.h"
#include "town/scene/position_entries.h"

/* Look up entry_id, update the script flags that go with it and return the matching response. */
u8 *apply_selected_scene_entry(SceneObjectSet *set, s32 unused, s32 entry_id) {
    return update_entry_flags_and_get_response(selected_scene_entry_position_table, selected_scene_entry_flag_table,
                                               set, entry_id);
}
