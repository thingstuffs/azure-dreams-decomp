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
void update_multi_form_actor_movement(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 mode;
    u8 *mode_table;
    u8 *current_table;

    mode = body->tail.scratch.beldo_large.pose;
    switch (mode) {
    case BELDO_FORM_FIRST:
        current_table = sprite->frameTable;
        mode_table = beldo_large_frame_set_2;
        break;
    case BELDO_FORM_UNUSED:
        current_table = sprite->frameTable;
        mode_table = beldo_large_frame_set_5;
        break;
    case BELDO_FORM_SECOND:
        current_table = sprite->frameTable;
        mode_table = beldo_large_frame_set_1;
        break;
    case BELDO_FORM_THIRD:
        current_table = sprite->frameTable;
        mode_table = beldo_large_frame_set_3;
        break;
    default:
        if (update_actor_transform_from_parent(body, position, sprite, actor) != 0) {
            if (check_actor_floor_trap(sprite, actor) > 0) {
                body->action_callback.handler = beldo_large_action_resume_address;
            }
        }
        return;
        return;
    }
    if (current_table != mode_table) {
        sprite->frameTable = mode_table;
        select_sprite_entry(sprite, *(u8 *)(VIEW_DIRECTION(actor->facing) /* BYTES: the offset is added to the table address by hand; indexing the table adds them in the other order. */
            + (u32) mode_table), 0);
    }

    if (update_actor_transform_from_parent(body, position, sprite, actor) != 0) {
        if (check_actor_floor_trap(sprite, actor) > 0) {
            body->action_callback.handler = beldo_large_action_resume_address;
        }
    }
}
