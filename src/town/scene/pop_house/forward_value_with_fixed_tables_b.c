#include "modules/town_ovl_64f0c0.h"
#include "town/scene/motion.h"
#include "town/scene.h"

/* Passes the value and line to the handler with its fixed strings. */
void *apply_pop_house_entry(SceneObjectSet *set, s32 unused, s32 line)
{
    (void)unused;
    return update_entry_flags_and_get_response(pop_house_selected_position_entries, pop_house_entry_required_flags, set, line);
}
