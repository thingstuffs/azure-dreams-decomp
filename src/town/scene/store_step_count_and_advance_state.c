#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene.h"
#include "town/scene/progress_data.h"
#include "shared/town_pointees.h"
#include "shared/town_root.h"

/* Store the step count and advance the state counter by twice that count plus one. */
void store_step_count_and_advance_state(s32 step_count) {
    Rec_D_80016000 *root;
    TownProgressState *state;
    s32 counter;

    root = town_scene_root;
    state = root->event_data;
    counter = state->running_total;
    scene_progress_step = step_count;
    counter = counter + 1;
    counter = counter + (step_count * 2);
    state->running_total = counter;
}
