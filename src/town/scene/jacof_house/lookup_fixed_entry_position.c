#include "town/scene/position_entries.h"
#include "town/scene/jacof_house_entries.h"

#include "town/scene.h"

/* Applies the Jacof house position table and checks its required flags. */
void *get_jacof_house_response(struct SceneObjectSet *set, s32 unused, s32 selection)
{
    (void)unused;
    return update_entry_flags_and_get_response(jacof_house_entry_response_entries, jacof_house_required_entry_flags, set, selection);
}
