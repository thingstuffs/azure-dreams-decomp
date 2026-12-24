#include "common.h"
#include "dungeon/monster/glacier.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "dungeon/actor.h"
#include "dungeon/player/object.h"
#include "dungeon/monster/glacier/direction_frames.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"
#include "shared/direction.h"
#include "dungeon/level/terrain_surface_height_api.h"



/* Updates staged movement toward a target tile and finalizes the action. */
void update_glacier_hit_recoil(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    s16 timer;
    s16 motion_timer;
    s16 countdown;
    s32 entity_addr;

    switch (body->action_phase) {
    case ACTOR_RECOIL_RETURN_HIT:
        apply_clamped_actor_value_delta(actor);
        body->action_timer = 4;
        body->action_phase++;
        if (actor->hp == 0) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            begin_actor_display_action(body, motion, sprite, &glacier_recoil_display_frames);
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
                dir_step_x[FACING_DIRECTION(actor->movement_facing)] << 19;
            motion->velocity_y.v =
                dir_step_y[FACING_DIRECTION(actor->movement_facing)] << 19;
            return;
        }
        if (timer != 0) {
            return;
        }
        motion->velocity_x.v =
            dir_step_x[FACING_DIRECTION(actor->movement_facing)] << 18;
        motion->velocity_y.v =
            dir_step_y[FACING_DIRECTION(actor->movement_facing)] << 18;
        body->action_timer = 12;
        body->action_phase++;
        return;

    case ACTOR_RECOIL_RETURN_GLIDE_BACK:
        if (actor->hp == 0) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            begin_actor_display_action(body, motion, sprite, &glacier_recoil_display_frames);
            return;
        }
        motion_timer = body->action_timer;

        if (motion_timer != 0) {
            s32 target_x;
            s32 current_x;
            s32 target_y;
            s32 current_y;

            target_x = tile_origin(sprite->tile_x);
            current_x = motion->x.w.i - TILE_SIZE / 2;

            motion->velocity_x.v =
                ((target_x - current_x) << 16) / motion_timer;
            target_y = tile_origin(sprite->tile_y);
            current_y = motion->y.w.i - TILE_SIZE / 2;

            motion->velocity_y.v = ((target_y - current_y) << 16)
            / body->action_timer;
        }
        countdown = body->action_timer--;
        if (countdown > 0) {
            return;
        }
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        body->action_phase++;
        return;

    case ACTOR_RECOIL_RETURN_SETTLE:
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x,
            sprite->tile_y);
        entity_addr = (s32)g_dungeon_status.pending_display_owner;
        if (entity_addr == (s32)NODE_HEADER(actor)) {
            g_dungeon_status.pending_display_owner = entity_addr & ~DISPLAY_OWNER_BUSY;
        }
        body->action_callback.handler = update_glacier_actor_behavior;
        return;
    }
}
