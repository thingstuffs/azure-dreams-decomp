#include "dungeon/actor/motion.h"
#include "shared/entity.h"
#include "common.h"
#include "dungeon/actor.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "dungeon/monster/beldo_large.h"
#include "engine/graphics.h"
#include "dungeon/monster/beldo_large_frames.h"

/*
 * Selects idle frames for Beldo's four forms, updates parent-relative movement, and handles the
 * floor-trap result.
 */
void update_multi_form_actor_movement(ActorRecord *object, ObjectPosition *update_param, SpriteFrameState *state, ActorRecord *input) {
    s32 mode;
    u8 *mode_table;
    u8 *current_table;

    mode = object->tail.scratch.beldo_large.pose;
    switch (mode) {
    case 0:
        current_table = state->frameTable;
        mode_table = beldo_large_frame_set_2;
        break;
    case 1:
        current_table = state->frameTable;
        mode_table = beldo_large_frame_set_5;
        break;
    case 2:
        current_table = state->frameTable;
        mode_table = beldo_large_frame_set_1;
        break;
    case 3:
        current_table = state->frameTable;
        mode_table = beldo_large_frame_set_3;
        break;
    default:
        if (update_actor_transform_from_parent(object, update_param, state, input) != 0) {
            if (check_actor_floor_trap(state, input) > 0) {
                object->unk_8C.handler = beldo_large_action_resume_address;
            }
        }
        return;
        return;
    }
    if (current_table != mode_table) {
        state->frameTable = mode_table;
        select_sprite_entry(state, *(u8 *)(VIEW_DIRECTION(input->facing) /* BYTES: the offset is added to the table address by hand; indexing the table adds them in the other order. */
            + (u32) mode_table), 0);
    }

    if (update_actor_transform_from_parent(object, update_param, state, input) != 0) {
        if (check_actor_floor_trap(state, input) > 0) {
            object->unk_8C.handler = beldo_large_action_resume_address;
        }
    }
    return;
}
