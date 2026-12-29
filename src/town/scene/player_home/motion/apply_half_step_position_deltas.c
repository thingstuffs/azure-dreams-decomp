#include "shared/town_person_ids.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/vector.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"
#include "town/scene/motion.h"
#include "town/scene.h"

/* Puts the player's position plus half of the given deltas into the script variables. */
void apply_half_step_position_deltas(SignedPair16 *deltas) {
    u16 first_delta;
    u16 second_delta;
    u32 shifted_delta;
    ScriptVariableBlock *first_target;
    ScriptVariableBlock *second_target;

    town_scene_root->services->anyone_now_pos_get(TOWN_PERSON_PLAYER);
    first_delta = deltas->x;
    first_target = town_scene_root->position;
    shifted_delta = (u32) first_delta << 0x10;
    first_target->variables[TOWN_VAR_X] += (s32) (((s32) shifted_delta >> 0x10) + (shifted_delta >> 0x1F)) >> 1;
    second_delta = deltas->y;
    second_target = town_scene_root->position;
    shifted_delta = (u32) second_delta << 0x10;
    second_target->variables[TOWN_VAR_Y] += (s32) (((s32) shifted_delta >> 0x10) + (shifted_delta >> 0x1F)) >> 1;
}
