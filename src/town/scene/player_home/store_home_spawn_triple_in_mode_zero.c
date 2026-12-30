#include "shared/town_event_state.h"
#include "common.h"
#include "town/scene/object.h"
#include "town/scene.h"

/* In selection mode zero, attach the three home spawn entries to the selected choice and return zero. Otherwise
 * return one. A further place of this source stores four entries. */
s32 store_home_spawn_triple_in_mode_zero(SceneObjectSet *set, s32 index) {
    if (town_event_state->selection_mode == HOME_EVENT_DEFAULT) {
        set->choices.rows[index].spawn_entries = build_home_triple_slot_spawn_offsets();
        return 0;
    }
    return 1;
}
