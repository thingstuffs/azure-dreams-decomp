#include "town/data.h"
#include "modules/town_ovl_6510c0.h"
#include "town/scene/motion.h"
#include "town/scene.h"

/* Passes the value and line to the handler with its fixed data tables. */
void *apply_selected_scene_entry(TownObjectSet *value, s32 unused, s32 line)
{
    return apply_entry_position(selected_scene_entry_position_table, selected_scene_entry_flag_table, value, line);
}
