#include "shared/town_event_state.h"
#include "common.h"
#include "town/scene/object.h"
#include "town/scene.h"

extern u8 *func_8001A7E8(void);

/* Store the queried value in the selected entry when the current state is 9. */
s32 store_lookup_in_state_9_entry(TownObjectSet *set, s32 entry_index) {
    if (town_event_state->selection_mode == 9) {
        set->choices[entry_index].value = func_8001A7E8();
        return 0;
    }
    return 1;
}
