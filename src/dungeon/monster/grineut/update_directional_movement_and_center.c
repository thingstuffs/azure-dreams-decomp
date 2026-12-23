#include "shared/actor_status_flags.h"
#include "common.h"
#include "dungeon/monster/grineut.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "dungeon/player/object.h"
#include "dungeon/data.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"




/* Updates directional movement and settles the actor at its tile center. */
void update_directional_movement_and_center(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity) {
    s32 direction;
    s16 timer;
    s32 tracked_entity;

    direction = FACING_DIRECTION(entity->movement_facing);
    switch (body->action_phase) {
    case ACTOR_RECOIL_LONG_HIT:
        apply_clamped_actor_value_delta(entity);
        motion->velocity_x.v = dir_step_x[direction] << 18;
        motion->velocity_y.v = dir_step_y[direction] << 18;
        body->action_phase++;

        if (entity->hp == 0) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            begin_actor_display_action(body, motion, sprite, grineut_slot_d_defeat_direction_frames);
            break;
        }
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_timer = 0;
            body->action_phase = ACTOR_RECOIL_LONG_SETTLE;
            break;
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
    case ACTOR_RECOIL_LONG_SLIDE:
        motion->velocity_x.v -= dir_step_x[direction] << 14;
        motion->velocity_y.v -= dir_step_y[direction] << 14;

        if (body->action_timer > 0) {
            body->action_timer--;
        } else if (sprite->flags & SPRITE_ANIM_DONE) {
            body->action_timer = 0;
        }

        if (body->action_timer != 0) {
            break;
        }
        if (entity->hp == 0) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            begin_actor_display_action(body, motion, sprite, grineut_slot_d_defeat_direction_frames);
            break;
        }
        sprite->frameTable = grineut_frame_set_10;
        select_sprite_entry(
            sprite,
            grineut_frame_set_10[VIEW_DIRECTION(entity->facing)],
            0);
        body->action_phase++;
        return;
        break;
    case ACTOR_RECOIL_LONG_SLIDE_AGAIN:
        motion->velocity_x.v -= dir_step_x[direction] << 14;
        motion->velocity_y.v -= dir_step_y[direction] << 14;
        if (!(sprite->flags & SPRITE_ANIM_DONE)) {
            break;
        }

        sprite->frameTable = grineut_frame_set_10;
        select_sprite_entry(
            sprite,
            grineut_frame_set_10[VIEW_DIRECTION(entity->facing)],
            0);
        body->action_timer = 8;
        body->action_phase++;
        break;
        break;
    case ACTOR_RECOIL_LONG_SETTLE:
        timer = body->action_timer;
        if (timer != 0) {
            s32 tile_x;
            s32 offset_x;
            s32 tile_y;
            s32 offset_y;

            tile_x = sprite->tile_x << 6;
            offset_x = motion->x.w.i - TILE_SIZE / 2;
            motion->velocity_x.v = ((tile_x - offset_x) << 15) / timer;
            tile_y = sprite->tile_y << 6;
            offset_y = motion->y.w.i - TILE_SIZE / 2;
            motion->velocity_y.v =
                ((tile_y - offset_y) << 15) / body->action_timer;
        }

        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }

        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        motion->x.v = ((sprite->tile_x << 6) + TILE_SIZE / 2) << 16;
        motion->y.v = ((sprite->tile_y << 6) + TILE_SIZE / 2) << 16;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);

        tracked_entity = (s32)g_dungeon_status.pending_display_owner;
        if (tracked_entity == (s32)NODE_HEADER(entity)) {
            g_dungeon_status.pending_display_owner = tracked_entity & ~DISPLAY_OWNER_BUSY;
        }
        body->action_callback.handler = grineut_slot_d_action_callback;
        break;
    }
}
