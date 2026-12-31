#include "common.h"
#include "town/player.h"
#include "town/scene.h"
#include "town/scene/motion.h"
#include "town/scene/pop_house/pop_house_entries.h"
#include "town/scene/pop_house/select_pop_house_response_by_floor_cycle.h"
#include "town/scene/position_entries.h"

/* What the people of the Pop house answer: the response by the flags, the flag of a choice, and the response by the
 * deepest floor.
 *
 * Inferred to be one original file, not proven: the routines stand side by side on the disc, and they use data that
 * nothing else uses. */

/* Returns the Pop house response for the set and person, using the required flags. */
u8 *apply_pop_house_entry(SceneObjectSet *set, s32 unused, s32 person_id) {
    (void)unused;
    return update_entry_flags_and_get_response(pop_house_selected_position_entries, pop_house_entry_required_flags, set,
                                               person_id);
}

/* If the set's entry flag is set, sets the chosen row's script flag, clears the entry flag and returns 1; else
 * returns 0. */
s32 forward_choice_flag_if_entry_flagged_pop_house(SceneObjectSet *set, s32 entry_index) {
    return apply_choice_flag_if_entry_flagged(set, entry_index);
}

/* Look up the speaker's Pop house response starting at the entry indexed by deepest floor modulo four. */
u8 *select_pop_house_response_by_floor_cycle(SceneObjectSet *set, s32 unused, s32 person_id) {
    s32 deepest_floor;

    deepest_floor = get_deepest_floor();
    return update_entry_flags_and_get_response(&pop_house_cycled_position_entries[deepest_floor % 4],
                                               pop_house_entry_required_flags, set, person_id);
}
