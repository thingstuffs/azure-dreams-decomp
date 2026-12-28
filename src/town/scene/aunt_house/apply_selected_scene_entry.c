#include "modules/town_ovl_64b0c0.h"
#include "town/scene/motion.h"
#include "town/scene.h"

/* Passes the value and line to the handler with its fixed data tables. */
void *apply_aunt_house_entry(SceneObjectSet *set, s32 unused, s32 line)
{
    return update_entry_flags_and_get_response(aunt_house_response_entries, aunt_house_flag_conditions, set, line);
}
