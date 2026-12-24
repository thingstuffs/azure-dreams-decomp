#include "shared/actor_status_flags.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "dungeon/actor.h"
#include "dungeon/player/object.h"
#include "dungeon/monster/nyuel.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"
#include "shared/direction.h"
#include "dungeon/level/terrain_surface_height_api.h"


/* Updates decaying movement and tile alignment before advancing or finishing the action. */
void update_decaying_movement_and_alignment(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor_data) {
    s16 timer;
    s32 tracked_actor;
    s32 velocity_x;
    s32 velocity_y;

    switch (body->action_phase) {
    case ACTOR_RECOIL_HIT:
        apply_clamped_actor_value_delta(actor_data);
        motion->velocity_x.v =
            dir_step_x[FACING_DIRECTION(actor_data->movement_facing)] << 19;
        motion->velocity_y.v =
            dir_step_y[FACING_DIRECTION(actor_data->movement_facing)] << 19;
        body->action_phase++;

        if (actor_data->hp == 0) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            begin_actor_display_action(body, motion, sprite, nyuel_frame_set);
            return;
        }
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_timer = 0;
            body->action_phase = ACTOR_RECOIL_SETTLE;
            return;
        }
        if (actor_data->flags1C & (ACTOR_MP_EMPTY | ACTOR_PARALYZED | ACTOR_ASLEEP)) {
            timer = 8;
        } else {
            timer = -1;
        }
        body->action_timer = timer;
                        /* fall through */

    case ACTOR_RECOIL_SLIDE:
        velocity_x = motion->velocity_x.v;
        motion->velocity_x.v = velocity_x - velocity_x / 4;
        velocity_y = motion->velocity_y.v;
        motion->velocity_y.v = velocity_y - velocity_y / 4;
        if (body->action_timer > 0) {
            body->action_timer--;
        } else if (sprite->flags & SPRITE_ANIM_DONE) {
            body->action_timer = 0;
        }
        if (body->action_timer != 0) {
            return;
        }
        if (actor_data->hp != 0) {
            body->action_timer = 8;
            body->action_phase++;
            return;
        }
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        begin_actor_display_action(body, motion, sprite, nyuel_frame_set);
        return;

    case ACTOR_RECOIL_SETTLE:
        timer = body->action_timer;
        if (timer > 0) {
            s32 target_x;
            s32 current_x;
            s32 target_y;
            s32 current_y;

            target_x = tile_origin(sprite->tile_x);
            current_x = motion->x.w.i - TILE_SIZE / 2;
            motion->velocity_x.v =
                ((target_x - current_x) << 16) / timer;
            target_y = tile_origin(sprite->tile_y);
            current_y = motion->y.w.i - TILE_SIZE / 2;
            motion->velocity_y.v =
                ((target_y - current_y) << 16) / body->action_timer;
        }
        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }
        if ((sprite->flags & SPRITE_ANIM_DONE) &&
            actor_data->hp == 0) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            begin_actor_display_action(body, motion, sprite, nyuel_frame_set);
            return;
        } else {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);

            tracked_actor = (s32)g_dungeon_status.pending_display_owner;
            if (tracked_actor == (s32)NODE_HEADER(actor_data)) {
                g_dungeon_status.pending_display_owner = tracked_actor & ~DISPLAY_OWNER_BUSY;
            }
            body->action_callback.handler = update_nyuel_behavior;
            return;
        }

    default:
        return;
    }
}
