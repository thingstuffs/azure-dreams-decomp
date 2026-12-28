#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/object_node.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "dungeon/player/object.h"







#include "dungeon/monster/barong.h"
#include "dungeon/actor.h"
#include "dungeon/data.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/terrain_surface_height_api.h"

/*
 * Runs Barong's hit recoil: knocks it back along movement_facing, glides it to its tile center, then clears the busy
 * mark of its pending display. At zero HP the defeat starts instead.
 */
void update_barong_recoil(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity)
{
    s16 timer;
    s16 old_timer;
    ObjectNodeHeader *owner_node;

    switch (body->action_phase) {
    case ACTOR_RECOIL_RETURN_HIT:
        apply_actor_hp_delta(entity);
        body->action_timer = 4;
        body->action_phase++;
        if (entity->creature.hp == 0) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            begin_actor_defeat_with_frames(body, motion, sprite, barong_defeat_direction_frames);
            return;
        }
        if (!(sprite->flags & SPRITE_OFFSCREEN)) {
            return;
        }
        body->action_timer = 0;
        body->action_phase = ACTOR_RECOIL_RETURN_SETTLE;
        return;

    case ACTOR_RECOIL_RETURN_KNOCK_BACK:
        timer = --body->action_timer;
        if (timer > 0) {
            motion->velocity_x.v =
                dir_step_x[FACING_DIRECTION(entity->creature.movement_facing)] << 19;
            motion->velocity_y.v =
                dir_step_y[FACING_DIRECTION(entity->creature.movement_facing)] << 19;
            return;
        }
        if (timer != 0) {
            return;
        }
        motion->velocity_x.v =
            dir_step_x[FACING_DIRECTION(entity->creature.movement_facing)] << 18;
        motion->velocity_y.v =
            dir_step_y[FACING_DIRECTION(entity->creature.movement_facing)] << 18;
        body->action_timer = 6;
        body->action_phase++;
        return;

    case ACTOR_RECOIL_RETURN_GLIDE_BACK:
        if (entity->creature.hp == 0) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            begin_actor_defeat_with_frames(body, motion, sprite, barong_defeat_direction_frames);
            return;
        }

        timer = body->action_timer;
        if (timer != 0) {
            motion->velocity_x.v = (distance_to_tile_center(sprite->tile_x, motion->x.w.i) << 16) / timer;
            motion->velocity_y.v = (distance_to_tile_center(sprite->tile_y, motion->y.w.i) << 16) / body->action_timer;
        }
        old_timer = body->action_timer--;
        if (old_timer > 0) {
            return;
        }
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        body->action_phase++;
        return;

    case ACTOR_RECOIL_RETURN_SETTLE:
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        if (sprite->frameTable == barong_hurt_direction_frames) {
            SELECT_VIEW_FRAMES(sprite, barong_direction_frames, entity->creature.facing);
        }
        owner_node = g_dungeon_status.pending_display_owner;
        if (owner_node == NODE_HEADER(entity)) {
            g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(owner_node);
        }
        body->action_callback.handler = update_barong_turn_action;
        body->action_id = ACTOR_STATE_NO_OP;
        return;

    default:
        return;
    }
}
