#include "engine/graphics/select_sprite_entry_api.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "dungeon/player/object.h"



#include "dungeon/monster/saber.h"
#include "dungeon/actor.h"
#include "dungeon/data.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"

/*
 * Runs Saber's hit recoil: knocks it back along its facing, glides it to its tile, then releases
 * the pending display owner and restores its behavior handler.
 */
void advance_saber_hit_recoil(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity) {
    s32 state;
    s16 timer;
    s16 timer_bits;
    s32 target_x;
    s32 current_x;
    s32 target_y;
    s32 current_y;
    s32 tracked_entity;

    state = body->action_phase;
    switch (state) {
    case ACTOR_RECOIL_RETURN_HIT:
        apply_clamped_actor_value_delta(entity);
        body->action_timer = 12;
        body->action_phase++;
        if (entity->hp == 0) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            begin_actor_display_action(body, motion, sprite, saber_frame_set);
            return;
        }
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_timer = 0;
            body->action_phase = ACTOR_RECOIL_RETURN_SETTLE;
        }
        return;

    case ACTOR_RECOIL_RETURN_KNOCK_BACK:
        timer_bits = --body->action_timer;
        timer = timer_bits;
        if (timer >= 11) {
            motion->velocity_x.v =
                dir_step_x[FACING_DIRECTION(entity->movement_facing)] << 20;
            motion->velocity_y.v =
                dir_step_y[FACING_DIRECTION(entity->movement_facing)] << 20;
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        if (timer >= 7) {
            motion->velocity_x.v /= 4;
            motion->velocity_y.v /= 4;
            return;
        }
        if (timer >= 2) {
            motion->velocity_x.v = motion->velocity_y.v = 0;
            return;
        }
        if (timer == state) {
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
            return;
        }
        if (timer != 0) {
            return;
        }
        timer = 4;
        body->action_timer = timer; body->action_phase++;
        return;

    case ACTOR_RECOIL_RETURN_GLIDE_BACK:
        if (entity->hp == 0) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            begin_actor_display_action(body, motion, sprite, saber_frame_set);
            return;
        }
        timer = body->action_timer;
        if (timer != 0) {
            target_x = sprite->tile_x << 6;
            current_x = motion->x.w.i - TILE_SIZE / 2;
            motion->velocity_x.v = ((target_x - current_x) << 16) / timer;
            target_y = sprite->tile_y << 6;
            current_y = motion->y.w.i - TILE_SIZE / 2;
            motion->velocity_y.v =
                ((target_y - current_y) << 16) / body->action_timer;
        }
        timer_bits = body->action_timer--;
        if (timer_bits > 0) {
            return;
        }
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        body->action_phase++;
        return;
    case ACTOR_RECOIL_RETURN_SETTLE:
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        if (sprite->frameTable == saber_frame_set_10) {
            sprite->frameTable = saber_direction_frames;
            select_sprite_entry(
                sprite,
                saber_direction_frames[VIEW_DIRECTION(entity->facing)],
                0);
        }
        tracked_entity = (s32)g_dungeon_status.pending_display_owner;
        if (tracked_entity == (s32)NODE_HEADER(entity)) {
            g_dungeon_status.pending_display_owner = tracked_entity & ~DISPLAY_OWNER_BUSY;
        }
        body->action_callback.handler = saber_behavior_entry;

        return;
    default:
        return;
    }
}
