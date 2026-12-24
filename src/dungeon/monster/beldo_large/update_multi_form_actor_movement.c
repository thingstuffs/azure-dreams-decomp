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
    switch (body->tail.scratch.beldo_large.pose) {
    case BELDO_FORM_FIRST:
        if (sprite->frameTable != beldo_large_frame_set_2) {
            SELECT_VIEW_FRAMES(sprite, beldo_large_frame_set_2, actor->facing);
        }
        break;
    case BELDO_FORM_UNUSED:
        if (sprite->frameTable != beldo_large_frame_set_5) {
            SELECT_VIEW_FRAMES(sprite, beldo_large_frame_set_5, actor->facing);
        }
        break;
    case BELDO_FORM_SECOND:
        if (sprite->frameTable != beldo_large_frame_set_1) {
            SELECT_VIEW_FRAMES(sprite, beldo_large_frame_set_1, actor->facing);
        }
        break;
    case BELDO_FORM_THIRD:
        if (sprite->frameTable != beldo_large_frame_set_3) {
            SELECT_VIEW_FRAMES(sprite, beldo_large_frame_set_3, actor->facing);
        }
        break;
    }

    if (update_actor_transform_from_parent(body, position, sprite, actor) != 0) {
        if (check_actor_floor_trap(sprite, actor) > 0) {
            body->action_callback.handler = update_multi_form_actor_control;
        }
    }
}
