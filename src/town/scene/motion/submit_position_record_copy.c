#include "common.h"
#include "shared/town_pointees.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/motion.h"

/* Builds a record from the current state and submits it after calling the first state callback. */
void submit_position_record_copy(void) {
    s32 record[6];
    TownResourceContext *state;

    state = town_scene_root;
    record[0] = state->position->x;
    record[1] = state->position->x;
    record[2] = 0;
    state->services->tcame_chase_set(0);
    town_scene_root->services->tcame_chase_fix_reset(record);
}
