#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/flags.h"

#include "town/scene/object.h"
#include "town/data.h"

/* Dispatch the selected state callback with the current context value. */
void dispatch_flag_test_state(void) {
    u8 state_index;
    TownObjectSet *state;

    /* BYTES: Indexing the table directly changes the address calculation (bytes-20261220-651). */
    state = (TownObjectSet *)((town_scene_root->unk_14 * 0x1C) + (unsigned long)installed_object_sets);
    state_index = state->flags;
    state->choices[state_index].text(state, state_index, ((s32)town_scene_root->unk_00));
}
