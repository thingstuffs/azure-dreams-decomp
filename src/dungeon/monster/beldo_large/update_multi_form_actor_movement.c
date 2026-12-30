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
void update_carried_beldo_large(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                ActorRecord *actor) {
    switch (body->tail.scratch.beldo_large.pose) {
    case BELDO_FORM_FIRST:
        if (sprite->frameTable != beldo_initial_form_direction_frames) {
            SELECT_VIEW_FRAMES(sprite, beldo_initial_form_direction_frames, actor->creature.facing);
        }
        break;
    case BELDO_FORM_UNUSED:
        if (sprite->frameTable != beldo_variant_form_direction_frames) {
            SELECT_VIEW_FRAMES(sprite, beldo_variant_form_direction_frames, actor->creature.facing);
        }
        break;
    case BELDO_FORM_SECOND:
        if (sprite->frameTable != beldo_mid_form_direction_frames) {
            SELECT_VIEW_FRAMES(sprite, beldo_mid_form_direction_frames, actor->creature.facing);
        }
        break;
    case BELDO_FORM_THIRD:
        if (sprite->frameTable != beldo_final_form_direction_frames) {
            SELECT_VIEW_FRAMES(sprite, beldo_final_form_direction_frames, actor->creature.facing);
        }
        break;
    }

    if (update_carried_actor(body, position, sprite, actor) != 0) {
        if (check_actor_floor_trap(sprite, actor) > 0) {
            body->action_callback.handler = update_beldo_large_turn;
        }
    }
}
