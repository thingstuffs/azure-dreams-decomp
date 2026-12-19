#include "town/scene/position_entries.h"
#include "town/scene/jacof_house_entries.h"

#include "town/scene.h"

/* Applies the Jacof house position table and checks its required flags. */
void *lookup_fixed_entry_position(struct TownObjectSet *context, s32 unused, s32 selection)
{
    (void)unused;
    return apply_entry_position(jacof_house_entry_response_entries, jacof_house_required_entry_flags, context, selection);
}
