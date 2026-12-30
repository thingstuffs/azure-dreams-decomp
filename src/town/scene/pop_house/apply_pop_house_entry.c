#include "town/scene/pop_house/pop_house_entries.h"
#include "town/scene/motion.h"
#include "town/scene.h"
#include "town/scene/position_entries.h"

/* Returns the Pop house response for the set and person, using the required flags. */
u8 *apply_pop_house_entry(SceneObjectSet *set, s32 unused, s32 person_id) {
    (void)unused;
    return update_entry_flags_and_get_response(pop_house_selected_position_entries, pop_house_entry_required_flags, set,
                                               person_id);
}
