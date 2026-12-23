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

/*
 * Runs Barong's hit recoil: knocks it back along its facing, glides it to its tile, then releases
 * the pending display owner.
 */
void update_barong_recoil(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity)
{
    s16 timer;
    s16 old_timer;
    s32 display_owner_addr;

    switch (body->action_phase) {
    case ACTOR_RECOIL_RETURN_HIT:
        apply_clamped_actor_value_delta(entity);
        body->action_timer = 4;
        body->action_phase++;
        if (entity->hp == 0) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            begin_actor_display_action(body, motion, sprite, barong_defeat_direction_frames);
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
                dir_step_x[FACING_DIRECTION(entity->movement_facing)] << 19;
            motion->velocity_y.v =
                dir_step_y[FACING_DIRECTION(entity->movement_facing)] << 19;
            return;
        }
        if (timer != 0) {
            return;
        }
        motion->velocity_x.v =
            dir_step_x[FACING_DIRECTION(entity->movement_facing)] << 18;
        motion->velocity_y.v =
            dir_step_y[FACING_DIRECTION(entity->movement_facing)] << 18;
        body->action_timer = 6;
        body->action_phase++;
        return;

    case ACTOR_RECOIL_RETURN_GLIDE_BACK:
        if (entity->hp == 0) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            begin_actor_display_action(body, motion, sprite, barong_defeat_direction_frames);
            return;
        }

        timer = body->action_timer;
        if (timer != 0) {
            s32 target_x;
            s32 current_x;
            s32 target_y;
            s32 current_y;

            target_x = sprite->tile_x << 6;
            current_x = motion->x.w.i - TILE_SIZE / 2;

            motion->velocity_x.v =
                ((target_x - current_x) << 16) / timer;
            target_y = sprite->tile_y << 6;
            current_y = motion->y.w.i - TILE_SIZE / 2;

            motion->velocity_y.v =
                ((target_y - current_y) << 16) /
                body->action_timer;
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
        if (sprite->frameTable == barong_frame_set_4) {
            sprite->frameTable = barong_direction_frames;
            select_sprite_entry(sprite,
                barong_direction_frames[VIEW_DIRECTION(entity->facing)], 0);
        }
        display_owner_addr = (s32)g_dungeon_status.pending_display_owner;
        if (display_owner_addr == (s32)NODE_HEADER(entity)) {
            g_dungeon_status.pending_display_owner = display_owner_addr & ~DISPLAY_OWNER_BUSY;
        }
        body->action_callback.handler = barong_action_resume_address;
        body->action_id = ACTOR_STATE_NO_OP;
        return;

    default:
        return;
    }
}
