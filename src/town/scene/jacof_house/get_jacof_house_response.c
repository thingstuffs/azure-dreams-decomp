#include "town/scene/position_entries.h"
#include "town/scene/jacof_house_entries.h"

#include "town/scene.h"

/* Returns the Jacof house response for the selection, using its required flags. */
u8 *get_jacof_house_response(struct SceneObjectSet *set, s32 unused, s32 selection) {
    (void)unused;
    return update_entry_flags_and_get_response(jacof_house_entry_response_entries, jacof_house_required_entry_flags,
                                               set, selection);
}
