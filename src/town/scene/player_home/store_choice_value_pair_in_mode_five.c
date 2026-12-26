#include "common.h"
#include "shared/town_event_state.h"
#include "town/scene.h"

s32 store_choice_value_pair_in_mode_five(SceneObjectSet *set, s32 index)
{
    if (town_event_state->selection_mode == 5) {
        set->choices.rows[index].value = prepare_stored_value_pair();
        return 0;
    }
    return 1;
}
