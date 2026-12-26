#include "shared/town_person_ids.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene.h"

/* Invoke town callbacks and initialize state values with mode-dependent adjustments. */
void run_scene_callbacks_with_mode_adjustments(void) {
    TownResourceContext **root_ptr;
    TownResourceContext *root;
    TownPositionState *state;

    root_ptr = &town_scene_root;
    (*root_ptr)->services->anyone_now_pos_get(TOWN_PERSON_MIA);
    (*root_ptr)->services->player_now_pos_get(1);
    (*root_ptr)->services->player_now_ang_get(1);

    root = *root_ptr;
    root->position->x = 11;
    root->position->y = 10;
    state = root->position;

    switch (state->script_var_0) {
    case 1:
        break;
    case 2:
        state->x++;
        return;
    case 0:
    case 3:
        state->x--;
        return;
    }
    root_ptr = &town_scene_root;
    state = (*root_ptr)->position;
    state->y--;
}
