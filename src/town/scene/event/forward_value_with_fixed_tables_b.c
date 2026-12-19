#include "modules/town_ovl_64f0c0.h"
#include "town/scene/motion.h"
#include "town/scene.h"

/* Passes the value and line to the handler with its fixed strings. */
void *apply_selected_scene_entry(TownObjectSet *value, s32 unused, s32 line)
{
    (void)unused;
    return apply_entry_position(pop_house_selected_position_entries, pop_house_entry_required_flags, value, line);
}
