#include "town/scene/aunt_house/apply_aunt_house_entry.h"
#include "town/scene/motion.h"
#include "town/scene.h"
#include "town/scene/position_entries.h"

/* Update flags for the selected aunt house line and return its response. */
u8 *apply_aunt_house_entry(SceneObjectSet *set, s32 unused, s32 line)
{
    return update_entry_flags_and_get_response(aunt_house_response_entries, aunt_house_flag_conditions, set, line);
}
