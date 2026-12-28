#include "shared/town_event_state.h"
#include "common.h"
#include "town/scene/object.h"
#include "town/scene.h"

/* Store the current handler in the object's table slot unless the global gate is set. */
s32 store_home_spawn_triple_in_mode_zero(SceneObjectSet *set, s32 index) {
    if (town_event_state->selection_mode == 0) {
        set->choices.rows[index].spawn_entries = build_home_triple_slot_spawn_offsets();
        return 0;
    }
    return 1;
}
