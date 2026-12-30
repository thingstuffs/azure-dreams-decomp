#include "town/scene/dispatch.h"
#include "town/scene/uncle_house_flags.h"
#include "town/scene/uncle_house_entries.h"
#include "town/scene/motion.h"
#include "town/scene.h"
#include "town/scene/position_entries.h"

/* Look up the uncle's house reply by entry, update its flags and set the entry flag if all required flags are set.
 * Return the reply. */
u8 *apply_uncle_house_entry(SceneObjectSet *set, s32 unused, s32 entry_id) {
    return update_entry_flags_and_get_response(uncle_house_entry_response_entries, uncle_house_required_entry_flags,
                                               set, entry_id);
}
