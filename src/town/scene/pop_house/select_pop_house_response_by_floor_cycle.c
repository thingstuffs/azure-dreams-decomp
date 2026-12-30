#include "town/scene/pop_house/select_pop_house_response_by_floor_cycle.h"
#include "town/player.h"
#include "town/scene/motion.h"
#include "town/scene.h"
#include "town/scene/position_entries.h"

/* Look up the speaker's Pop house response starting at the entry indexed by deepest floor modulo four. */
u8 *select_pop_house_response_by_floor_cycle(SceneObjectSet *set, s32 unused, s32 person_id) {
    s32 deepest_floor;

    deepest_floor = get_deepest_floor();
    return update_entry_flags_and_get_response(&pop_house_cycled_position_entries[deepest_floor % 4],
                                               pop_house_entry_required_flags, set, person_id);
}
