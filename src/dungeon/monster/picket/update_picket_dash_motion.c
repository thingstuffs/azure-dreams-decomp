#include "shared/actor_status_flags.h"
#include "common.h"
#include "dungeon/monster/picket_frames.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "shared/actor_action.h"
#include "dungeon/actor.h"
#include "dungeon/player/object.h"
#include "dungeon/monster/picket.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"
#include "shared/direction.h"
#include "dungeon/level/terrain_surface_height_api.h"


/* Update directional motion, then settle the entity at its grid position. */
void update_picket_dash_motion(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity) {
    s16 *direction_y;
    s32 direction;
    s32 tracked_entity;
    s16 *directions_x;
    s16 ticks_left;
    s32 phase;
    u16 duration;
    s32 target_x;
    s32 current_x;
    s32 target_y;
    s32 current_y;

    ticks_left = (u16)body->action_timer - 1;
    direction = FACING_DIRECTION(entity->movement_facing);
    phase = body->action_phase;
    body->action_timer = ticks_left;
    switch (phase) {
    case ACTOR_RECOIL_HIT:
        apply_clamped_actor_value_delta(entity);
        directions_x = dir_step_x;
        motion->velocity_x.v =
            directions_x[direction] << 0x12;
        motion->velocity_y.v =
            dir_step_y[direction] << 0x12;
        body->action_phase++;

        if (entity->hp == 0) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            begin_actor_display_action(body, motion, sprite, picket_frame_set);
            return;
        }
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_timer = 0;
            body->action_phase = ACTOR_RECOIL_SETTLE;
            return;
        }

        duration = 6;
        if (entity->flags1C & (ACTOR_MP_EMPTY | ACTOR_PARALYZED | ACTOR_ASLEEP)) {
            duration = 8;
        }
        body->action_timer = duration;

        motion->velocity_x.v -= motion->velocity_x.v / 4;
        motion->velocity_y.v -= motion->velocity_y.v / 4;
                        /* fall through */
    case ACTOR_RECOIL_SLIDE:
        directions_x = dir_step_x;
        direction_y = dir_step_y + direction;
        motion->velocity_x.v -=
            directions_x[direction] << 0xE;
        motion->velocity_y.v -= *direction_y << 0xE;

        if (body->action_timer != 0) {
            return;
        }
        if (entity->hp == 0) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            begin_actor_display_action(body, motion, sprite, picket_frame_set);
        } else {
            body->action_timer = 6;
            body->action_phase++;
        }
        return;
    case ACTOR_RECOIL_SETTLE:
        if (ticks_left != 0) {
            target_x = tile_origin(sprite->tile_x);
            current_x = motion->x.w.i - TILE_SIZE / 2;
            motion->velocity_x.v = (target_x - current_x) << 0x10 >> 1;
            target_y = tile_origin(sprite->tile_y);
            current_y = motion->y.w.i - TILE_SIZE / 2;
            motion->velocity_y.v = (target_y - current_y) << 0x10 >> 1;

            if (body->action_timer > 0) {
                return;
            }
        }

        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);

        tracked_entity = (s32)g_dungeon_status.pending_display_owner;
        if (tracked_entity == (s32)NODE_HEADER(entity)) {
            g_dungeon_status.pending_display_owner = tracked_entity & ~DISPLAY_OWNER_BUSY;
        }
        body->action_callback.handler = update_picket_behavior;
        break;
    default:
        return;
    }
}
