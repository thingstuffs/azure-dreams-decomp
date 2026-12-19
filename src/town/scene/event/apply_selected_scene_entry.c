#include "modules/town_ovl_64b0c0.h"
#include "town/scene/motion.h"
#include "town/scene.h"

/* Passes the value and line to the handler with its fixed data tables. */
void *apply_selected_scene_entry(TownObjectSet *value, s32 unused, s32 line)
{
    return apply_entry_position(aunt_house_response_entries, aunt_house_flag_conditions, value, line);
}
