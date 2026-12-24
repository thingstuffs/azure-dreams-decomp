#include "shared/actor_status_flags.h"
#include "dungeon/monster/mandara.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "dungeon/actor.h"
#include "dungeon/player/object.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"
#include "shared/direction.h"
#include "dungeon/level/terrain_surface_height_api.h"


/* Updates directional motion, then recenters the entity on its tile and finishes the action. */
void update_motion_and_recenter_entity(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity) {
    s16 timer;
    s32 tracked_entity;
    s32 direction;

    direction = FACING_DIRECTION(entity->movement_facing);

    switch (body->action_phase) {
    case ACTOR_RECOIL_HIT:
        apply_clamped_actor_value_delta(entity);
        motion->velocity_x.v = dir_step_x[direction] << 17;
        motion->velocity_y.v = dir_step_y[direction] << 17;
        body->action_phase++;

        if (entity->hp == 0) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            begin_actor_display_action(body, motion, sprite, mandara_defeat_direction_frames);
            return;
        }
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_timer = 0;
            body->action_phase = ACTOR_RECOIL_SETTLE;
            return;
        }
        if (entity->flags1C & (ACTOR_MP_EMPTY | ACTOR_PARALYZED | ACTOR_ASLEEP)) {
            timer = 8;
        } else {
            timer = -1;
        }
        body->action_timer = timer;

        motion->velocity_x.v -= motion->velocity_x.v / 4;
        motion->velocity_y.v -= motion->velocity_y.v / 4;
                        /* fall through */

    case ACTOR_RECOIL_SLIDE:
        motion->velocity_x.v -= dir_step_x[direction] << 14;
        motion->velocity_y.v -= dir_step_y[direction] << 14;
        if (body->action_timer > 0) {
            body->action_timer--;
        } else if (sprite->flags & SPRITE_ANIM_DONE) {
            body->action_timer = 0;
        }
        if (body->action_timer != 0) {
            return;
        }
        if (entity->hp == 0) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            begin_actor_display_action(body, motion, sprite, mandara_defeat_direction_frames);
            return;
        }
        body->action_timer = 8;
        body->action_phase++;
        return;

    case ACTOR_RECOIL_SETTLE:
        if (body->action_timer != 0) {
            s32 target_x;
            s32 current_x;
            s32 target_z;
            s32 current_z;

            target_x = tile_origin(sprite->tile_x);
            current_x = motion->x.w.i - TILE_SIZE / 2;
            motion->velocity_x.v =
                ((target_x - current_x) << 15) >> 1;

            target_z = tile_origin(sprite->tile_y);
            current_z = motion->y.w.i - TILE_SIZE / 2;
            motion->velocity_y.v =
                ((target_z - current_z) << 15) >> 1;
        }
        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);

        tracked_entity = (s32)g_dungeon_status.pending_display_owner;
        if (tracked_entity == (s32)NODE_HEADER(entity)) {
            g_dungeon_status.pending_display_owner = tracked_entity & ~DISPLAY_OWNER_BUSY;
        }
        body->action_callback.handler = update_mandara_behavior;
        return;

    default:
        return;
    }
}
