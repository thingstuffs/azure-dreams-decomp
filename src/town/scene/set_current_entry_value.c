#include "common.h"
#include "town/scene/script_hooks.h"
#include "shared/record_ptrs.h"
#include "town/scene.h"
#include "shared/town_root.h"

typedef struct {
    u8 unk0[8];
    s32 count;
    u8 unk0c[0x34];
    s32 *base;
} State;

/* Store the value in the first word of the current state entry. */
void set_current_entry_value(s32 value, s32 unused_1, s32 unused_2, s32 unused_3) {
    State *state = (State *)town_scene_root;

    state->base[state->count * 2] = value;
}
